// safe::synchronized<T>: a reader-writer lock that owns its data (Rust's
// RwLock<T>, folly::Synchronized<T>).
//
// Many threads may read at once, one may write. A raw std::shared_lock does
// not stop a method from writing a field under the reader lock, so Safe C++
// refuses std::shared_mutex; synchronized hands out the data only through a
// guard that says which lock it holds:
//
//   safe::synchronized<std::vector<int>> g;
//   { auto r = g.read(); n = r.get().size(); }     // shared: const T&
//   { auto w = g.write(); w.get().push_back(1); }  // exclusive: T&
//
// What the borrow checker sees is what it sees for safe::guarded<T>
// (guarded.hpp): each guard borrows the synchronized (lifetime parameter a,
// read() and write() are lifetimebound), and is [[gsl::Owner]], so a
// reference from get() may not be used after the guard is gone and the lock
// released. A guard cannot be copied or moved, and it holds a pointer, so it
// never goes to another thread. A read_guard has no non-const get(): readers
// get only const T&.
//
// Threads share one as std::shared_ptr<const safe::synchronized<T>> (read()
// and write() are const). Unlike guarded<T> it has no API notes entry: a
// const synchronized<T> may be shared exactly when a const T may (nothing in T
// hands out a writable reference through const, as a const unique_ptr<U>
// does), which is Rust's rule (RwLock<T> is Sync when T is Send + Sync) and
// what the checker already asks of a std::shared_ptr<const T>.
//
// A thread that takes a lock on a synchronized it already holds, in either
// mode, stops the program (std::shared_mutex makes that undefined
// behaviour, and a writer waiting on its own reader deadlocks).
#pragma once
#include "config.hpp"

#include <algorithm>
#include <cstdlib>
#include <shared_mutex>
#include <type_traits>
#include <utility>
#include <vector>

namespace safe {

template <class T> class synchronized;

namespace detail {
// The synchronized objects this thread holds a lock on, in either mode.
inline std::vector<const void *> &rw_held() {
  static thread_local std::vector<const void *> held;
  return held;
}
inline void rw_enter(const void *g) {
  std::vector<const void *> &held = rw_held();
  if (std::find(held.begin(), held.end(), g) != held.end())
    std::abort();
  held.push_back(g);
}
inline void rw_leave(const void *g) {
  std::vector<const void *> &held = rw_held();
  held.erase(std::find(held.begin(), held.end(), g));
}
} // namespace detail

template <class T> class SAFE_CXX_OWNER SAFE_CXX_LIFETIME_PARAMS(a) read_guard {
public:
  read_guard(const read_guard &) = delete;
  read_guard(read_guard &&) = delete;
  read_guard &operator=(const read_guard &) = delete;
  read_guard &operator=(read_guard &&) = delete;
  ~read_guard() { g_->unlock_shared(); }

  const T &get() const SAFE_CXX_LIFETIMEBOUND { return g_->value_; }
  const T &operator*() const SAFE_CXX_LIFETIMEBOUND { return g_->value_; }

private:
  friend class synchronized<T>;
  SAFE_CXX_LIFETIMES(a = g)
  explicit read_guard(const synchronized<T> &g) : g_(&g) {
    g_->lock_shared_now();
  }
  SAFE_CXX_LIFETIME(a) const synchronized<T> *g_;
};

template <class T> class SAFE_CXX_OWNER SAFE_CXX_LIFETIME_PARAMS(a) write_guard {
public:
  write_guard(const write_guard &) = delete;
  write_guard(write_guard &&) = delete;
  write_guard &operator=(const write_guard &) = delete;
  write_guard &operator=(write_guard &&) = delete;
  ~write_guard() { g_->unlock(); }

  // Const twins, as std containers have: a reference from a const call is
  // a shared borrow, which a write through it would end.
  T &get() SAFE_CXX_LIFETIMEBOUND { return g_->value_; }
  const T &get() const SAFE_CXX_LIFETIMEBOUND { return g_->value_; }
  T &operator*() SAFE_CXX_LIFETIMEBOUND { return g_->value_; }
  const T &operator*() const SAFE_CXX_LIFETIMEBOUND { return g_->value_; }

private:
  friend class synchronized<T>;
  SAFE_CXX_LIFETIMES(a = g)
  explicit write_guard(const synchronized<T> &g) : g_(&g) { g_->lock_now(); }
  SAFE_CXX_LIFETIME(a) const synchronized<T> *g_;
};

template <class T> class SAFE_CXX_OWNER synchronized {
public:
  template <class U = T,
            std::enable_if_t<std::is_default_constructible_v<U>, int> = 0>
  synchronized() : value_() {}
  explicit synchronized(T v) : value_(std::move(v)) {}
  synchronized(const synchronized &) = delete;
  synchronized &operator=(const synchronized &) = delete;

  // Const: threads share a synchronized by std::shared_ptr<const ...>; the
  // lock, not constness, is what keeps them apart.
  read_guard<T> read() const SAFE_CXX_LIFETIMEBOUND {
    return read_guard<T>(*this);
  }
  write_guard<T> write() const SAFE_CXX_LIFETIMEBOUND {
    return write_guard<T>(*this);
  }

private:
  friend class read_guard<T>;
  friend class write_guard<T>;
  void lock_shared_now() const {
    detail::rw_enter(this);
    m_.lock_shared();
  }
  void unlock_shared() const {
    m_.unlock_shared();
    detail::rw_leave(this);
  }
  void lock_now() const {
    detail::rw_enter(this);
    m_.lock();
  }
  void unlock() const {
    m_.unlock();
    detail::rw_leave(this);
  }
  mutable std::shared_mutex m_;
  mutable T value_{};
};

} // namespace safe
