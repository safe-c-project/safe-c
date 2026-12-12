// The lock rules are body rules, so an __unsafe body is not checked for them:
// an __unsafe method or block may read a monitor field through another name
// (adb's CHECK_LOOPER_THREAD), and a method of an __unsafe class may wait on a
// condition variable right after taking its own lock, as a monitor's may.
// Checked bodies keep every rule, and callers of __unsafe code are checked.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify %t/use.cpp

//--- sys/mutex
#define _LIBCPP_VERSION 210000
namespace std {
inline namespace __1 {
struct mutex {
  void lock();
  void unlock();
};
template <class M> struct unique_lock {
  explicit unique_lock(M &m);
  ~unique_lock();
};
template <class M> struct scoped_lock {
  explicit scoped_lock(M &m);
  ~scoped_lock();
};
struct condition_variable {
  void wait(unique_lock<mutex> &l);
  void notify_all();
};
} // namespace __1
} // namespace std

//--- use.cpp
#include <mutex>

class Looper {
  std::mutex m_;
  int thread_id_ = 0;

public:
  __unsafe bool on_looper(int self) {
    Looper &l = *this;
    return l.thread_id_ == self;
  }
  bool on_looper_block(int self) {
    std::scoped_lock<std::mutex> g(m_);
    bool on = false;
    __unsafe {
      Looper &l = *this;
      on = l.thread_id_ == self;
    }
    return on;
  }
  bool on_looper_checked(int self) {
    std::scoped_lock<std::mutex> g(m_);
    Looper &l = *this;
    return l.thread_id_ == self; // expected-error {{a monitor field of another instance is not allowed in Safe C++}}
  }
  int peek() { // expected-error {{a monitor method that does not lock first is not allowed in Safe C++}}
    return thread_id_;
  }
};

// A checked caller of the __unsafe method is still checked.
bool caller(Looper &l, int n) {
  int a[2] = {1, 2};
  return l.on_looper(a[n + 1]); // expected-error {{a C array}}
}

class __unsafe Waiter {
  std::mutex m_;
  std::condition_variable cv_;
  bool stopped_ = false;

public:
  void wait() {
    std::unique_lock<std::mutex> l(m_);
    while (!stopped_)
      cv_.wait(l);
  }
  // Past the start of a checked method the wait is still refused.
  void wait_late() {
    std::unique_lock<std::mutex> l(m_);
    bool seen = stopped_;
    while (!seen)
      cv_.wait(l); // expected-error {{a condition variable wait past the start of a method is not allowed in Safe C++}}
  }
  __unsafe void wait_late_unsafe() {
    std::unique_lock<std::mutex> l(m_);
    bool seen = stopped_;
    while (!seen)
      cv_.wait(l);
  }
  void stop() {
    std::scoped_lock<std::mutex> g(m_);
    stopped_ = true;
    cv_.notify_all();
  }
};
