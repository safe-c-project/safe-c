// safe::guarded<T>: a mutex that owns its data (Rust's Mutex<T>).
//
// A monitor class (safe-cxx.md, Threads) has to be written for each shared
// type. guarded<T> holds any T behind a std::mutex and hands it out only
// through a guard that holds the lock:
//
//   safe::guarded<std::vector<int>> g;
//   { auto l = g.lock(); l.get().push_back(1); }   // unlocked here
//
// What the borrow checker sees:
// - guard has a lifetime parameter that borrows the guarded (lock() is
//   lifetimebound): a guard may not outlive its guarded.
// - guard is also [[gsl::Owner]]: a reference from get() borrows the guard
//   object only (the elision rule for owners), so it may not be used after
//   the guard is gone and the lock released. Writing through it ends other
//   references from the same guard, as for a std container, but not the
//   guard's own borrow of the guarded (a reference that also borrowed the
//   guarded, as view or __unsafe classes give, would end it on any write).
// - A guard cannot be copied or moved, and it holds a pointer, so it never
//   goes to another thread.
// Threads may share a guarded<T> (std::shared_ptr<safe::guarded<T>>) when T
// may move between threads: safecxx-std.apinotes marks guarded sync.
//
// Locking a guarded the same thread already holds stops the program (a
// std::mutex locked twice by one thread is undefined behaviour).
#pragma once
#include "config.hpp"

#include <atomic>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>

namespace safe {

template <class T> class guarded;

template <class T> class SAFE_CXX_OWNER SAFE_CXX_LIFETIME_PARAMS(a) guard {
public:
  guard(const guard &) = delete;
  guard(guard &&) = delete;
  guard &operator=(const guard &) = delete;
  guard &operator=(guard &&) = delete;
  ~guard() { g_->unlock(); }

  // Const twins, as std containers have: a reference from a const call is
  // a shared borrow, which a write through it would end.
  T &get() SAFE_CXX_LIFETIMEBOUND { return g_->value_; }
  const T &get() const SAFE_CXX_LIFETIMEBOUND { return g_->value_; }
  T &operator*() SAFE_CXX_LIFETIMEBOUND { return g_->value_; }
  const T &operator*() const SAFE_CXX_LIFETIMEBOUND { return g_->value_; }

private:
  friend class guarded<T>;
  SAFE_CXX_LIFETIMES(a = g)
  explicit guard(const guarded<T> &g) : g_(&g) { g_->lock_now(); }
  SAFE_CXX_LIFETIME(a) const guarded<T> *g_;
};

template <class T> class SAFE_CXX_OWNER guarded {
public:
  template <class U = T,
            std::enable_if_t<std::is_default_constructible_v<U>, int> = 0>
  guarded() : value_() {}
  explicit guarded(T v) : value_(std::move(v)) {}
  guarded(const guarded &) = delete;
  guarded &operator=(const guarded &) = delete;

  // Const: threads share a guarded by std::shared_ptr; the lock, not
  // constness, is what keeps them apart.
  guard<T> lock() const SAFE_CXX_LIFETIMEBOUND { return guard<T>(*this); }

private:
  friend class guard<T>;
  void lock_now() const {
    if (owner_.load(std::memory_order_relaxed) == std::this_thread::get_id())
      std::abort();
    m_.lock();
    owner_.store(std::this_thread::get_id(), std::memory_order_relaxed);
  }
  void unlock() const {
    owner_.store(std::thread::id(), std::memory_order_relaxed);
    m_.unlock();
  }
  mutable std::mutex m_;
  // Only the thread holding the lock sets it to its own id, so no other
  // thread ever reads its own id here: relaxed is enough.
  mutable std::atomic<std::thread::id> owner_{};
  mutable T value_{};
};

} // namespace safe
