// A smart pointer result holds an object unless the function declares it
// _Nullable: callers dereference it unchecked, so a return that may be null is
// refused. A _Nullable result may be null, and callers check it.

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-smart-ptr -verify -verify-ignore-unexpected=note %s

#include <memory>

struct T {
  int v = 0;
};
std::unique_ptr<T> _Nullable find(int key);
std::unique_ptr<T> make();

std::unique_ptr<T> null_literal(bool c) {
  if (c)
    return nullptr; // expected-error {{returning a value that may be null from a function whose result is not declared _Nullable is not allowed in Safe C++; return std::make_unique(...) or a pointer checked non-null first, or declare the result 'std::unique_ptr<T> _Nullable' so callers check it}}
  return std::make_unique<T>();
}
std::unique_ptr<T> empty_braces() {
  return {}; // expected-error {{returning a value that may be null}}
}
std::shared_ptr<const T> shared_null() {
  return nullptr; // expected-error {{returning a value that may be null}}
}
std::unique_ptr<T> maybe_local(bool c) {
  std::unique_ptr<T> p;
  if (c)
    p = std::make_unique<T>();
  return p; // expected-error {{returning a value that may be null}}
}
std::unique_ptr<T> from_nullable_call() {
  return find(1); // expected-error {{returning a value that may be null}}
}
// A parameter taken by value may be empty.
std::unique_ptr<T> pass_through(std::unique_ptr<T> p) {
  return p; // expected-error {{returning a value that may be null}}
}
struct Base {
  virtual std::unique_ptr<T> create();
  virtual std::unique_ptr<T> _Nullable lookup();
  virtual ~Base() = default;
};
struct Derived : Base {
  std::unique_ptr<T> create() override {
    return nullptr; // expected-error {{returning a value that may be null}}
  }
  // The result is _Nullable on the method it overrides.
  std::unique_ptr<T> lookup() override { return nullptr; }
};
int in_lambda() {
  auto f = []() -> std::unique_ptr<T> {
    return nullptr; // expected-error {{returning a value that may be null}}
  };
  return f()->v;
}

std::unique_ptr<T> _Nullable declared(bool c) {
  if (c)
    return nullptr;
  return std::make_unique<T>();
}
std::unique_ptr<T> allowed(bool c, std::unique_ptr<T> p, const std::shared_ptr<T> &s) {
  if (c)
    return make();
  std::unique_ptr<T> q = find(2);
  if (q)
    return q;
  if (p)
    return p;
  std::unique_ptr<T> r = std::make_unique<T>();
  r->v = s->v;
  return r;
}
std::shared_ptr<T> copy_of(const std::shared_ptr<T> &s) { return s; }
int caller() {
  std::unique_ptr<T> a = make();
  std::unique_ptr<T> b = declared(true);
  int n = a->v;
  if (b)
    n += b->v;
  return n;
}
