// An element a standard view or iterator hands out (sp[0], sv.front(), *it,
// it->second) lives in what the view points into, not in the view object, so
// returning it from a function that took the view by value is fine (#249).
// An element of a view of a local stays an error, and so does a reference
// to the view object itself (a = b, ++it).

// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify %t/use.cpp

//--- sys/vector
#pragma clang system_header
#pragma once
#define _LIBCPP_VERSION 210000
namespace std {
inline namespace __1 {
using size_t = decltype(sizeof(0));
template <class P> class __bounded_iter {
  P p_;

public:
  using iterator_category = int;
  decltype(*P()) operator*() const;
  P operator->() const;
  __bounded_iter &operator++();
};
template <class P> bool operator==(__bounded_iter<P>, __bounded_iter<P>);
template <class T> class [[gsl::Owner]] vector {
  T *p_ = nullptr;

public:
  using iterator = __bounded_iter<T *>;
  using const_iterator = __bounded_iter<const T *>;
  vector();
  vector(const vector &);
  ~vector();
  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;
  T *data();
  size_t size() const;
  void push_back(const T &);
};
template <class A, class B> struct pair {
  A first;
  B second;
};
} // namespace __1
} // namespace std

//--- sys/span
#pragma clang system_header
#include <vector>
namespace std {
inline namespace __1 {
template <class T> class [[gsl::Pointer]] span {
  T *p_ = nullptr;
  size_t n_ = 0;

public:
  span() = default;
  span(vector<T> &v [[clang::lifetimebound]]);
  T &front() const;
  T &operator[](size_t i) const;
};
} // namespace __1
} // namespace std

//--- sys/string_view
#pragma clang system_header
namespace std {
inline namespace __1 {
template <class C> struct char_traits {};
template <class C, class T = char_traits<C>> class basic_string;
template <class C, class T = char_traits<C>>
class [[gsl::Pointer]] basic_string_view {
  const C *p_ = nullptr;
  size_t n_ = 0;

public:
  basic_string_view() = default;
  basic_string_view(const basic_string<C, T> &s [[clang::lifetimebound]]);
  const C &front() const;
  basic_string_view substr(size_t pos, size_t n) const;
};
template <class C, class T> class [[gsl::Owner]] basic_string {
  C buf_[16] = {};

public:
  basic_string() = default;
  basic_string(const C *) {}
  ~basic_string() {}
};
using string = basic_string<char>;
using string_view = basic_string_view<char>;
} // namespace __1
} // namespace std

//--- sys/algorithm
#pragma clang system_header
namespace std {
inline namespace __1 {
template <class It, class T> It find(It first, It last, const T &value);
} // namespace __1
} // namespace std

//--- use.cpp
#include <algorithm>
#include <span>
#include <string_view>
#include <vector>

int &span_front(std::span<int> sp) {
  return sp.front();
}

int &span_index(std::span<int> sp) {
  return sp[0];
}

const char &sv_front(std::string_view sv) {
  return sv.front();
}

const int &find_ref(const std::vector<int> &v, int target) {
  auto it = std::find(v.begin(), v.end(), target);
  return *it;
}

std::string &first_value(std::vector<std::pair<int, std::string>> &v) {
  return v.begin()->second;
}

void push_to_first(std::vector<std::pair<int, std::vector<int>>> &v, int x) {
  auto &bucket = v.begin()->second;
  bucket.push_back(x);
}

int &h() {
  std::vector<int> v;
  std::span<int> sp(v); // expected-error {{stack memory associated with local variable 'v' is returned}}
  return sp.front(); // expected-note {{returned here}}
}

const int &k() {
  std::vector<int> v;
  return *v.begin(); // expected-error {{stack memory associated with local variable 'v' is returned}} expected-note {{returned here}}
}

int &of_temporary_span() {
  std::vector<int> v;
  return std::span<int>(v)[0]; // expected-error {{stack memory associated with local variable 'v' is returned}} expected-note {{returned here}}
}

std::string_view m() {
  std::string s = "x";
  std::string_view sv = s; // expected-error {{stack memory associated with local variable 's' is returned}}
  return sv.substr(0, 1); // expected-note {{returned here}}
}

const std::vector<int>::const_iterator &pre_increment(std::vector<int>::const_iterator it) {
  return ++it; // expected-warning {{reference to stack memory associated with parameter 'it' returned}} expected-error {{stack memory associated with parameter 'it' is returned}} expected-note {{returned here}} expected-note {{result of call to 'operator++' aliases the storage of parameter 'it'}}
}
