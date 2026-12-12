// std::source_location's file_name() and function_name() point at strings
// the compiler emitted for the whole run, not into the object, so a view of
// one outlives the source_location (#248). Its other methods (line, column)
// return numbers, so none of them hands out a borrow. A class of the same
// name outside std still borrows from its object.

// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify %t/use.cpp

//--- sys/source_location
#pragma clang system_header
#define _LIBCPP_VERSION 210000
namespace std {
inline namespace __1 {
struct source_location {
  static source_location current() noexcept;
  const char *file_name() const noexcept;
  const char *function_name() const noexcept;
  unsigned line() const noexcept;

private:
  const void *impl_ = nullptr;
};
} // namespace __1
} // namespace std

//--- sys/string_view
#pragma clang system_header
namespace std {
inline namespace __1 {
using size_t = decltype(sizeof(0));
template <class C> struct char_traits {};
template <class C, class T = char_traits<C>>
class [[gsl::Pointer]] basic_string_view {
  const C *p_ = nullptr;
  size_t n_ = 0;

public:
  basic_string_view() = default;
  basic_string_view(const C *s);
};
using string_view = basic_string_view<char>;
} // namespace __1
} // namespace std

//--- use.cpp
#include <source_location>
#include <string_view>

std::string_view file_from_param(std::source_location loc = std::source_location::current()) {
  return loc.file_name();
}

std::string_view func_from_param(std::source_location loc = std::source_location::current()) {
  return loc.function_name();
}

std::string_view file_from_temp() {
  std::string_view f = std::source_location::current().file_name();
  return f;
}

const char *raw_from_local() {
  std::source_location loc = std::source_location::current();
  return loc.function_name();
}

namespace mine {
struct source_location {
  char buf[8] = {};
  const char *file_name() const { return buf; }
};
} // namespace mine

const char *not_std() {
  mine::source_location loc;
  return loc.file_name(); // expected-warning {{address of stack memory associated with local variable 'loc' returned}} expected-error {{stack memory associated with local variable 'loc' is returned}} expected-note {{returned here}}
}
