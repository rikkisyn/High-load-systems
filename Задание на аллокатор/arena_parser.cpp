#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <new>

const size_t PACKET_COUNT = 300'000;

// Версия на куче
struct Node
{
  std::string key;
  std::string value;
  std::vector<Node *> children;
};

Node *parse_packet(size_t packet_id)
{
  auto *root = new Node{"root", "", {}};
  for (int i = 0; i < 5; ++i)
  {
    auto *child = new Node{"sensor_" + std::to_string(i), std::to_string(packet_id * i), {}};
    for (int j = 0; j < 3; ++j)
    {
      child->children.push_back(new Node{"metric_" + std::to_string(j), "value_" + std::to_string(j), {}});
    }
    root->children.push_back(child);
  }
  return root;
}

void delete_tree(Node *node)
{
  for (auto *c : node->children)
  {
    delete_tree(c);
  }
  delete node;
}

size_t aggregate(const Node *n)
{
  size_t s = n->key.size() + n->value.size();
  for (auto *c : n->children)
  {
    s += aggregate(c);
  }
  return s;
}

// Версия на арене
class SimpleArena
{
public:
  explicit SimpleArena(size_t bytes) : capacity(bytes), offset(0)
  {
    buffer = new char[bytes];
  }
  SimpleArena(const SimpleArena &) = delete;
  SimpleArena &operator=(const SimpleArena &) = delete;

  void *allocate(size_t bytes, size_t align = alignof(std::max_align_t))
  {
    size_t aligned = (offset + align - 1) & ~(align - 1);
    if (aligned + bytes > capacity)
    {
      return nullptr;
    }
    offset = aligned + bytes;
    return buffer + aligned;
  }
  void reset()
  {
    offset = 0;
  }
  ~SimpleArena()
  {
    delete[] buffer;
  }

private:
  char *buffer;
  size_t capacity;
  size_t offset;
};

struct FastNode
{
  std::string_view key;
  std::string_view value;
  FastNode **children;
  size_t child_count;
};

static std::string_view arena_number(SimpleArena &arena, size_t v)
{
  char tmp[24];
  size_t n = 0;
  do
  {
    tmp[n++] = '0' + v % 10;
    v /= 10;
  } while (v);
  char *p = static_cast<char *>(arena.allocate(n, 1));
  for (size_t i = 0; i < n; ++i)
    p[i] = tmp[n - 1 - i];
  return std::string_view{p, n};
}

static FastNode *make_node(SimpleArena &arena, std::string_view key, std::string_view value, size_t child_count)
{
  auto *n = new (arena.allocate(sizeof(FastNode), alignof(FastNode))) FastNode{key, value, nullptr, child_count};
  if (child_count)
  {
    n->children = static_cast<FastNode **>(arena.allocate(child_count * sizeof(FastNode *), alignof(FastNode *)));
  }
  return n;
}

FastNode *parse_packet_optimized(SimpleArena &arena, size_t packet_id)
{
  static const std::string_view sensor_keys[5] = {"sensor_0", "sensor_1", "sensor_2", "sensor_3", "sensor_4"};
  static const std::string_view metric_keys[3] = {"metric_0", "metric_1", "metric_2"};
  static const std::string_view metric_vals[3] = {"value_0", "value_1", "value_2"};

  FastNode *root = make_node(arena, "root", "", 5);
  for (int i = 0; i < 5; ++i)
  {
    FastNode *child = make_node(arena, sensor_keys[i], arena_number(arena, packet_id * i), 3);
    for (int j = 0; j < 3; ++j)
      child->children[j] = make_node(arena, metric_keys[j], metric_vals[j], 0);
    root->children[i] = child;
  }
  return root;
}

size_t aggregate(const FastNode *n)
{
  size_t s = n->key.size() + n->value.size();
  for (size_t i = 0; i < n->child_count; ++i)
    s += aggregate(n->children[i]);
  return s;
}

int main()
{
  using Clock = std::chrono::steady_clock;
  auto ms = [](auto a, auto b) 
  { 
    return std::chrono::duration<double, std::milli>(b - a).count(); 
  };

  size_t sum_heap = 0;
  auto t0 = Clock::now();
  for (size_t i = 0; i < PACKET_COUNT; ++i)
  {
    Node *p = parse_packet(i);
    sum_heap += aggregate(p);
    delete_tree(p);
  }
  auto t1 = Clock::now();

  SimpleArena arena(1 << 20);
  size_t sum_arena = 0;
  auto t2 = Clock::now();
  for (size_t i = 0; i < PACKET_COUNT; ++i)
  {
    FastNode *p = parse_packet_optimized(arena, i);
    sum_arena += aggregate(p);
    arena.reset();
  }
  auto t3 = Clock::now();

  std::cout << "Heap:  " << ms(t0, t1) << " ms (checksum " << sum_heap << ")\n";
  std::cout << "Arena: " << ms(t2, t3) << " ms (checksum " << sum_arena << ")\n";
  return sum_heap == sum_arena ? 0 : 1;
}
