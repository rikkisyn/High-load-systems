#include <benchmark/benchmark.h>

#include <mutex>
#include <optional>
#include <stack>

#include "lockfree_stack.cpp"

class mutex_stack
{
public:
  void push(int value)
  {
    std::lock_guard<std::mutex> lock(m);
    data.push(value);
  }
  std::optional<int> pop()
  {
    std::lock_guard<std::mutex> lock(m);
    if (data.empty())
      return std::nullopt;
    int value = data.top();
    data.pop();
    return value;
  }

private:
  std::mutex m;
  std::stack<int> data;
};

template <class Stack>
static void BM_PushPop(benchmark::State &state)
{
  static Stack st;
  for (auto _ : state)
  {
    st.push(1);
    benchmark::DoNotOptimize(st.pop());
  }
}

#define STACK_BENCH(Stack) \
  BENCHMARK_TEMPLATE(BM_PushPop, Stack)->ThreadRange(1, 8)->Iterations(500'000)->UseRealTime()

STACK_BENCH(lockfree_stack<int>);
STACK_BENCH(mutex_stack);

BENCHMARK_MAIN();