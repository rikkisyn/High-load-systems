#pragma once

#include <condition_variable>
#include <cstddef>
#include <mutex>

class RWLock
{
public:
  enum class Mode
  {
    READER_PRIORITY,
    WRITER_PRIORITY,
    FAIR
  };

  explicit RWLock(Mode m = Mode::FAIR) : mode(m) {}

  // Exclusive (writers)
  void AcquireExclusive()
  {
    std::unique_lock<std::mutex> lk(m);
    const std::size_t ticket = next_ticket++;
    ++waiting_writers;
    while (!can_write(ticket))
    {
      cv.wait(lk);
    }
    --waiting_writers;
    writer_active = true;
    ++now_serving;
  }
  void ReleaseExclusive()
  {
    {
      std::lock_guard<std::mutex> lk(m);
      writer_active = false;
    }
    cv.notify_all();
  }

  // Shared (readers)
  void AcquireShared()
  {
    std::unique_lock<std::mutex> lk(m);
    const std::size_t ticket = next_ticket++;
    ++waiting_readers;
    while (!can_read(ticket))
    {
      cv.wait(lk);
    }
    --waiting_readers;
    ++active_readers;
    ++now_serving;
    if (mode == Mode::FAIR)
    {
      cv.notify_all();
    }
  }
  void ReleaseShared()
  {
    bool last;
    {
      std::lock_guard<std::mutex> lk(m);
      last = (--active_readers == 0);
    }
    if (last)
    {
      cv.notify_all();
    }
  }

  void lock() { 
    AcquireExclusive();
  }
  void unlock() { 
    ReleaseExclusive(); 
  }
  void lock_shared() { 
    AcquireShared(); 
  }
  void unlock_shared() { 
    ReleaseShared(); 
  }

private:
  Mode mode;
  std::mutex m;
  std::condition_variable cv;
  std::size_t active_readers = 0, waiting_readers = 0, waiting_writers = 0;
  bool writer_active = false;
  std::size_t next_ticket = 0, now_serving = 0;


  bool can_read(std::size_t ticket) const
  {
    switch (mode)
    {
    case Mode::READER_PRIORITY:
      return !writer_active;
    case Mode::WRITER_PRIORITY:
      return !writer_active && waiting_writers == 0;
    default:
      return ticket == now_serving && !writer_active;
    }
  }
  bool can_write(std::size_t ticket) const
  {
    bool free = !writer_active && active_readers == 0;
    switch (mode)
    {
    case Mode::READER_PRIORITY:
      return free && waiting_readers == 0;
    case Mode::WRITER_PRIORITY:
      return free;
    default:
      return free && ticket == now_serving;
    }
  }
};