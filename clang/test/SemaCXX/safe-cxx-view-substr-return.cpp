// sv.substr(1) borrows what sv views, not the variable sv: returning it from
// a function that took the view by value is fine (#199). Returning a view of
// a local or temporary string stays an error.

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-string-view -verify %s

#include <string_view>

std::string_view slice(std::string_view sv) { return sv.substr(1); }
std::string_view slice_from_ref(const std::string &s) {
  std::string_view v = s;
  return v.substr(1);
}
std::string_view identity(std::string_view sv) { return sv; }
std::string_view via_local(std::string_view sv) {
  auto r = sv.substr(1);
  return r;
}

std::string_view of_local() {
  std::string local = "abc";
  std::string_view v = local; // expected-error {{stack memory associated with local variable 'local' is returned}}
  return v.substr(1); // expected-note {{returned here}}
}
std::string_view of_temporary() {
  return std::string_view(std::string("abc")).substr(1); // expected-error {{stack memory associated with temporary object is returned}} expected-note {{returned here}}
}
std::string_view of_by_value(std::string s) {
  std::string_view v = s; // expected-error {{stack memory associated with parameter 's' is returned}}
  return v.substr(1); // expected-note {{returned here}}
}
