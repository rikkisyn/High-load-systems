#include <atomic>
#include <iostream>
#include <thread>
#include <vector>

#include "rwlock.cpp"

static void readers_share(RWLock &lock)
{
  std::atomic<int> inside{0};
  auto reader = [&]
  {
    lock.lock_shared();
    ++inside;
    while (inside < 2)
      std::this_thread::yield();
    lock.unlock_shared();
  };
  std::thread r1(reader), r2(reader);
  r1.join();
  r2.join();
}

static bool writer_is_exclusive(RWLock &lock)
{
  int a = 0, b = 0;
  std::atomic<bool> ok{true};
  auto writer = [&]
  {
    for (int i = 0; i < 10000; ++i)
    {
      lock.lock();
      ++a;
      std::this_thread::yield();
      ++b;
      lock.unlock();
    }
  };
  auto reader = [&]
  {
    for (int i = 0; i < 10000; ++i)
    {
      lock.lock_shared();
      if (a != b)
        ok = false;
      lock.unlock_shared();
    }
  };
  std::vector<std::thread> threads;
  for (int i = 0; i < 2; ++i)
  {
    threads.emplace_back(writer);
    threads.emplace_back(reader);
  }
  for (auto &t : threads)
    t.join();
  return ok && a == 20000 && b == 20000;
}

int main()
{
  bool all_ok = true;
  for (auto mode : {RWLock::Mode::READER_PRIORITY, RWLock::Mode::WRITER_PRIORITY, RWLock::Mode::FAIR})
  {
    RWLock lock(mode);
    readers_share(lock);
    all_ok &= writer_is_exclusive(lock);
  }
  std::cout << (all_ok ? "OK" : "ERROR") << "\n";
  return all_ok ? 0 : 1;
}