#include <atomic>
#include <iostream>
#include <thread>
#include <vector>

#include "lockfree_stack.cpp"

static bool lifo()
{
  lockfree_stack<int> st;
  st.push(1);
  st.push(2);
  return st.pop() == 2 && st.pop() == 1 && !st.pop();
}

static bool threads()
{
  const int THREADS = 4, ITER = 100'000;
  lockfree_stack<int> st;
  std::atomic<long long> sum{0};

  std::vector<std::thread> ts;
  for (int t = 0; t < THREADS; ++t)
    ts.emplace_back([&]
                    { for (int i = 1; i <= ITER; ++i) {
        st.push(i);
        sum += st.pop().value_or(0);
      } });
  for (auto &t : ts)
    t.join();

  const long long expected = 1LL * THREADS * ITER * (ITER + 1) / 2;
  return sum == expected && st.is_empty();
}

int main()
{
  const bool ok = lifo() && threads();
  std::cout << (ok ? "OK\n" : "ERROR\n");
  return ok ? 0 : 1;
}