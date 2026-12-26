#include <cstddef>
#include <cstdint>
#include <iostream>
#include <new>
#include <random>
#include <vector>

struct UserSession
{
  uint64_t id;
  char name[32];
  uint32_t score;
};

template <typename T>
class PoolAllocator
{
  union Slot
  {
    Slot *next;
    alignas(T) char storage[sizeof(T)];
  };

private:
  Slot *slots;
  Slot *free_head;

public:
  explicit PoolAllocator(size_t count) : slots(new Slot[count]), free_head(nullptr)
  {
    for (size_t i = count; i-- > 0;)
    {
      slots[i].next = free_head;
      free_head = &slots[i];
    }
  }
  PoolAllocator(const PoolAllocator &) = delete;
  PoolAllocator &operator=(const PoolAllocator &) = delete;
  ~PoolAllocator()
  {
    delete[] slots;
  }

  void *allocate()
  {
    if (!free_head)
      return nullptr;
    Slot *s = free_head;
    free_head = s->next;
    return s;
  }

  void deallocate(void *p)
  {
    Slot *s = static_cast<Slot *>(p);
    s->next = free_head;
    free_head = s;
  }
};

int main()
{
  PoolAllocator<UserSession> pool(2);
  void *a = pool.allocate();
  void *b = pool.allocate();
  bool full = pool.allocate() == nullptr; 
  pool.deallocate(a);
  bool reused = pool.allocate() == a; 

  bool ok = a && b && a != b && full && reused;
  std::cout << (ok ? "OK\n" : "ERROR\n");
  return ok ? 0 : 1;
}