// safe::join(f1, a1, f2, a2, ...): runs f1(a1), f2(a2), ... each on its own
// thread and returns when all of them are done (rayon::join, Rust's
// std::thread::scope with one borrow per thread).
//
//   std::vector<int> left = ..., right = ...;
//   safe::join([](std::vector<int> &v) { std::sort(v.begin(), v.end()); }, left,
//              [](std::vector<int> &v) { std::sort(v.begin(), v.end()); }, right);
//   // both sorted here
//
// Why each thread may hold a reference into the caller's locals without a
// data race or a dangling reference, using only rules the checker already has:
// - Every thread is joined before join returns, so a reference it was given
//   cannot outlive the call. The caller is blocked inside the call, so it
//   cannot touch the objects meanwhile.
// - Each a_i is a non-const lvalue (the static_assert below), and the call
//   exclusivity rule refuses an argument that overlaps a mutable reference
//   argument, so no two threads get the same object or parts of one.
// - std::jthread is named among join's template arguments, so the checker
//   treats join like any library function that builds a thread from its
//   arguments: every argument's type must be one that may move to another
//   thread. A lambda with a by-reference capture, a view or a raw pointer is
//   refused; a T& is allowed only when T itself may move between threads.
// - Each f_i is copied into its thread, so no two threads share a functor.
// An exception escaping f_i ends the program (std::jthread's rule).
#pragma once
#include "config.hpp"

#include <thread>
#include <type_traits>
#include <utility>

// std::jthread is C++20 (libc++ 20, libstdc++ 10); without it the header declares nothing.
#ifdef __cpp_lib_jthread
namespace safe {

namespace detail {
template <class F, class A, class... Rest>
void join_spawn(std::jthread *out, F &&f, A &a, Rest &&...rest) {
  *out = std::jthread([g = std::decay_t<F>(std::forward<F>(f)), &a]() mutable { g(a); });
  if constexpr (sizeof...(Rest) > 0)
    join_spawn(out + 1, std::forward<Rest>(rest)...);
}
} // namespace detail

template <class Thread = std::jthread, class... Ts>
SAFE_CXX_VOUCHED void join(Ts &&...ts) {
  static_assert(std::is_same_v<Thread, std::jthread>,
                "safe::join: Thread is fixed; it names std::jthread so the checker "
                "checks every argument as one given to a thread");
  static_assert(sizeof...(Ts) >= 2 && sizeof...(Ts) % 2 == 0,
                "safe::join takes pairs: a function, then the object it works on");
  [[maybe_unused]] constexpr bool args_ok = [] {
    bool ok = true;
    std::size_t i = 0;
    ((ok = ok && (i++ % 2 == 0 ||
                  (std::is_lvalue_reference_v<Ts> &&
                   !std::is_const_v<std::remove_reference_t<Ts>>))),
     ...);
    return ok;
  }();
  static_assert(args_ok, "safe::join: each object must be a non-const named object; "
                         "move a const one into the function by value instead");
  Thread threads[sizeof...(Ts) / 2];
  detail::join_spawn(threads, std::forward<Ts>(ts)...);
} // each std::jthread joins here, before the references it holds can dangle

} // namespace safe
#endif
