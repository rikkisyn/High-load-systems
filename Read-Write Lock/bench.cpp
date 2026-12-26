#include <benchmark/benchmark.h>

#include <array>
#include <mutex>
#include <numeric>
#include <shared_mutex>

#include "rwlock.cpp"

template <RWLock::Mode M>
struct MyLock : RWLock
{
  MyLock() : RWLock(M) {}
};

template <class Lock>
static void BM_ReadWrite(benchmark::State &state)
{
  static Lock lock; // общие для всех потоков
  static std::array<int, 64> data{};
  const int write_percent = static_cast<int>(state.range(0));
  int i = 0;

  for (auto _ : state)
  {
    if (write_percent > 0 && ++i % (100 / write_percent) == 0)
    {
      std::unique_lock<Lock> guard(lock);
      for (int &x : data)
        ++x;
      benchmark::ClobberMemory();
    }
    else
    {
      std::shared_lock<Lock> guard(lock);
      int sum = std::accumulate(data.begin(), data.end(), 0);
      benchmark::DoNotOptimize(sum);
    }
  }
  state.SetItemsProcessed(state.iterations());
}

#define RW_BENCH(Lock)                                                      \
  BENCHMARK_TEMPLATE(BM_ReadWrite, Lock)                                    \
      ->ArgName("write%")->Arg(0)->Arg(10)->Arg(50)                         \
      ->Threads(1)->Threads(4)->Threads(8)                                  \
      ->UseRealTime()

RW_BENCH(std::shared_mutex);
RW_BENCH(MyLock<RWLock::Mode::READER_PRIORITY>);
RW_BENCH(MyLock<RWLock::Mode::WRITER_PRIORITY>);
RW_BENCH(MyLock<RWLock::Mode::FAIR>);

BENCHMARK_MAIN();
