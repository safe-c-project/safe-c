// safe::result<T>: a T, or the std::error_code saying why there is none.
//
// Under C++23 it is std::expected<T, std::error_code> and safe::fail(ec) is
// std::unexpected(ec). Before C++23 it is a small class with the subset of
// std::expected's API listed below, so the same user code builds in both:
//   explicit operator bool, has_value(), operator*, operator->, value()
//   (throws std::system_error on an error), error(), value_or(v).
// Safe C++ refuses *r and r-> on a result that may hold an error, as for
// std::expected; r.value() stays allowed (it throws).
#pragma once
#include "config.hpp"

#include <cerrno>
#include <system_error>
#include <type_traits>
#include <utility>

#if defined(__has_include) && __has_include(<version>)
#include <version>
#endif

#if defined(__cpp_lib_expected) && __cpp_lib_expected >= 202202L
#include <expected>

namespace safe {
template <class T> using result = std::expected<T, std::error_code>;
SAFE_CXX_VOUCHED inline std::unexpected<std::error_code>
fail(std::error_code ec) {
  return std::unexpected<std::error_code>(ec);
}
SAFE_CXX_VOUCHED inline std::unexpected<std::error_code> fail(std::errc e) {
  return std::unexpected<std::error_code>(std::make_error_code(e));
}
} // namespace safe

#else
#include <cstdlib>
#include <new>

namespace safe {

// What fail() returns: converts to an error result of any T.
class SAFE_CXX_OWNER failure {
public:
  explicit failure(std::error_code ec) noexcept : ec_(ec) {}
  const std::error_code &error() const noexcept { return ec_; }

private:
  std::error_code ec_;
};

SAFE_CXX_VOUCHED inline failure fail(std::error_code ec) { return failure(ec); }
SAFE_CXX_VOUCHED inline failure fail(std::errc e) {
  return failure(std::make_error_code(e));
}

namespace detail {
[[noreturn]] inline void throw_result_error(const std::error_code &ec) {
  throw std::system_error(ec);
}
} // namespace detail

// [[gsl::Owner]]: a reference from *r or value() borrows r, as one from a
// std::optional does.
template <class T> class SAFE_CXX_OWNER result {
  static_assert(!std::is_reference<T>::value, "result<T&> is not supported");

public:
  using value_type = T;
  using error_type = std::error_code;

  // As std::expected: a default-built result holds a value-initialized T.
  result() : ok_(true) { ::new (&val_) T(); }
  template <class U = T,
            typename std::enable_if<
                std::is_constructible<T, U &&>::value &&
                    !std::is_same<typename std::decay<U>::type,
                                  result>::value &&
                    !std::is_same<typename std::decay<U>::type,
                                  failure>::value,
                int>::type = 0>
  result(U &&v) : ok_(true) {
    ::new (&val_) T(std::forward<U>(v));
  }
  result(const failure &f) : ok_(false) { ::new (&err_) std::error_code(f.error()); }
  result(const result &o) : ok_(o.ok_) {
    if (ok_)
      ::new (&val_) T(o.val_);
    else
      ::new (&err_) std::error_code(o.err_);
  }
  result(result &&o) noexcept(std::is_nothrow_move_constructible<T>::value)
      : ok_(o.ok_) {
    if (ok_)
      ::new (&val_) T(std::move(o.val_));
    else
      ::new (&err_) std::error_code(o.err_);
  }
  result &operator=(result o) {
    destroy();
    ok_ = false;
    // T's move may throw with the old value gone: this is then an error, not
    // a value that was destroyed. (A guard, not a try: the header also builds
    // with -fno-exceptions.)
    struct Guard {
      result *r;
      std::error_code e;
      ~Guard() {
        if (!r->ok_)
          ::new (&r->err_) std::error_code(e);
      }
    } g{this, o.ok_ ? std::make_error_code(std::errc::operation_canceled)
                    : o.err_};
    if (o.ok_) {
      ::new (&val_) T(std::move(o.val_));
      ok_ = true;
    }
    return *this;
  }
  ~result() { destroy(); }

  explicit operator bool() const noexcept { return ok_; }
  bool has_value() const noexcept { return ok_; }

  // Safe C++ refuses these unless r was checked. On an error they stop the
  // program, as hardened libc++'s std::expected does (that catches a
  // temporary, which the compile-time check does not follow).
  T &operator*() & SAFE_CXX_LIFETIMEBOUND {
    assert_value();
    return val_;
  }
  const T &operator*() const & SAFE_CXX_LIFETIMEBOUND {
    assert_value();
    return val_;
  }
  T &&operator*() && SAFE_CXX_LIFETIMEBOUND {
    assert_value();
    return std::move(val_);
  }
  T *operator->() SAFE_CXX_LIFETIMEBOUND {
    assert_value();
    return &val_;
  }
  const T *operator->() const SAFE_CXX_LIFETIMEBOUND {
    assert_value();
    return &val_;
  }

  T &value() & SAFE_CXX_LIFETIMEBOUND {
    check();
    return val_;
  }
  const T &value() const & SAFE_CXX_LIFETIMEBOUND {
    check();
    return val_;
  }
  T &&value() && SAFE_CXX_LIFETIMEBOUND {
    check();
    return std::move(val_);
  }
  // The error. With a value there is none, and the program stops, as in
  // hardened libc++'s std::expected.
  const std::error_code &error() const SAFE_CXX_LIFETIMEBOUND {
    if (ok_)
      std::abort();
    return err_;
  }
  template <class U> T value_or(U &&v) const & {
    return ok_ ? val_ : static_cast<T>(std::forward<U>(v));
  }
  template <class U> T value_or(U &&v) && {
    return ok_ ? std::move(val_) : static_cast<T>(std::forward<U>(v));
  }

private:
  void check() const {
    if (!ok_)
      detail::throw_result_error(err_);
  }
  void assert_value() const {
    if (!ok_)
      std::abort();
  }
  void destroy() {
    if (ok_)
      val_.~T();
    else
      err_.~error_code();
  }
  bool ok_;
  union {
    T val_;
    std::error_code err_;
  };
};

template <> class SAFE_CXX_OWNER result<void> {
public:
  using value_type = void;
  using error_type = std::error_code;

  result() noexcept = default;
  result(const failure &f) noexcept : ok_(false), err_(f.error()) {}

  explicit operator bool() const noexcept { return ok_; }
  bool has_value() const noexcept { return ok_; }
  void operator*() const noexcept {}
  void value() const {
    if (!ok_)
      detail::throw_result_error(err_);
  }
  const std::error_code &error() const SAFE_CXX_LIFETIMEBOUND { return err_; }

private:
  bool ok_ = true;
  std::error_code err_;
};

} // namespace safe
#endif

namespace safe {
namespace detail {
inline auto last_error() { return fail(std::error_code(errno, std::system_category())); }
} // namespace detail
} // namespace safe
