#pragma once

#include <atomic>
#include <optional>
#include <utility>

template <typename T>
class lockfree_stack
{
  struct Node
  {
    T value;
    Node *next;          
    Node *next_removed = nullptr; 
  };

public:
  lockfree_stack() = default;
  lockfree_stack(const lockfree_stack &) = delete;
  lockfree_stack &operator=(const lockfree_stack &) = delete;

  void push(T value)
  {
    Node *node = new Node{std::move(value), head.load()};
    while (!head.compare_exchange_weak(node->next, node))
    {
    }
  }

  std::optional<T> pop()
  {
    Node *node = head.load();
    while (node && !head.compare_exchange_weak(node, node->next))
    {
    }
    if (!node)
      return std::nullopt;

    std::optional<T> result(std::move(node->value));

    node->next_removed = removed.load();
    while (!removed.compare_exchange_weak(node->next_removed, node))
    {
    }
    return result;
  }

  bool is_empty() const { return head.load() == nullptr; }

  ~lockfree_stack()
  {
    for (Node *n = head.load(); n;)
      delete std::exchange(n, n->next);
    for (Node *n = removed.load(); n;)
      delete std::exchange(n, n->next_removed);
  }

private:
  std::atomic<Node *> head{nullptr};
  std::atomic<Node *> removed{nullptr};
};