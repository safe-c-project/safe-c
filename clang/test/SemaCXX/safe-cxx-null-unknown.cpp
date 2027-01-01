// A smart pointer nothing proves to hold an object may be null: the result of
// a swap, of '?:', of std::exchange, a name bound by reference, what a lambda
// captured. A value with no rule of its own is not taken to be full.

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-smart-ptr -verify %s

#include <memory>

using U = std::unique_ptr<int>;
using S = std::shared_ptr<int>;

int swapped() {
  U p = std::make_unique<int>(1);
  U q;
  std::swap(p, q);
  return *p; // expected-error {{dereferencing 'p', which may be null here}}
}
int swapped_member() {
  U p = std::make_unique<int>(1);
  U q;
  p.swap(q);
  return *p; // expected-error {{dereferencing 'p', which may be null here}}
}
int swapped_after_check(U &q0) {
  U p = std::make_unique<int>(1);
  U q;
  if (p) {
    std::swap(p, q);
    return *p; // expected-error {{dereferencing 'p', which may be null here}}
  }
  return 0;
}
int one_of_two(bool c) {
  U p = c ? std::make_unique<int>(1) : nullptr;
  return *p; // expected-error {{dereferencing 'p', which may be null here}}
}
int old_value() {
  U q;
  U p = std::exchange(q, std::make_unique<int>(1));
  return *p; // expected-error {{dereferencing 'p', which may be null here}}
}
int after_comma(int n) {
  S b;
  S p = (++n, b);
  return *p; // expected-error {{dereferencing 'p', which may be null here}}
}
int cast() {
  S b;
  S p = static_cast<S>(b);
  return *p; // expected-error {{dereferencing 'p', which may be null here}}
}
int through_get() {
  U p;
  return *p.get(); // expected-error {{dereferencing what 'get()' gives for a smart pointer that may be null here}}
}
int by_reference() {
  S b;
  const S &r = b;
  return *r; // expected-error {{dereferencing 'r', which may be null here}}
}
int emptied_under_a_reference() {
  S b = std::make_shared<int>(1);
  const S &r = b;
  b.reset();
  return *r; // expected-error {{dereferencing 'r', which may be null here}}
}

// A capture by reference holds whatever it does when the lambda runs.
int captured_by_reference() {
  S s = std::make_shared<int>(1);
  auto f = [&s] { return *s; }; // expected-error {{dereferencing 's', which may be null here}}
  s.reset();
  return f();
}
// A copy is proven where the lambda is made.
int copied_null() {
  S s;
  auto f = [s] { return *s; }; // expected-error {{capturing 's', which may be null here}}
  return f();
}
int moved_in_null() {
  U p;
  auto f = [q = std::move(p)] { return *q; }; // expected-error {{capturing 'q', which may be null here}}
  return f();
}
// A mutable lambda can empty its copy in one call and read it in the next.
int copied_mutable() {
  S s = std::make_shared<int>(1);
  auto f = [s]() mutable { return *s; }; // expected-error {{dereferencing 's', which may be null here}}
  return f();
}

// Accepted.
int fine(bool c) {
  U p = std::make_unique<int>(1);
  U q = std::make_unique<int>(2);
  std::swap(p, q);
  U r = c ? std::make_unique<int>(3) : std::make_unique<int>(4);
  S s = std::make_shared<int>(5);
  auto copy = [s] { return *s; };
  auto ref = [&s] { return s ? *s : 0; };
  auto own = [o = std::move(r)] { return *o; };
  const S &name = s;
  int direct = *p + *q + *name + *p.get();
  return direct + copy() + ref() + own();
}
