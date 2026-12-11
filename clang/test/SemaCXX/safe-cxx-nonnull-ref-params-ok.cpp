// What a non-null smart pointer reference parameter allows (see
// safe-cxx-nonnull-ref-params.cpp for what it refuses).

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-smart-ptr -verify %s
// expected-no-diagnostics

#include <memory>

struct T {
  int v = 0;
  void bump() { ++v; }
};

void replace(std::unique_ptr<T> &p) { p = std::make_unique<T>(); }
std::unique_ptr<T> take(std::unique_ptr<T> &p) {
  return std::exchange(p, std::make_unique<T>());
}
int read(std::unique_ptr<T> &p) {
  p->bump();
  return (*p).v + p->v;
}
void passOn(std::unique_ptr<T> &p) { replace(p); }
void share(std::shared_ptr<T> &s) { s = std::make_shared<T>(); }

int caller() {
  auto p = std::make_unique<T>();
  replace(p);
  read(p);
  take(p);
  return p->v;
}

// A _Nullable reference parameter may be emptied; the caller checks after.
void mayEmpty(std::unique_ptr<T> _Nullable &p) { p.reset(); }
int checked() {
  auto p = std::make_unique<T>();
  mayEmpty(p);
  if (!p)
    return 0;
  return p->v;
}
void fill(std::unique_ptr<T> _Nullable &p) {
  if (!p)
    p = std::make_unique<T>();
}
int emptyLocal() {
  std::unique_ptr<T> p;
  fill(p);
  return p ? p->v : 0;
}

struct Holder {
  std::unique_ptr<T> m = std::make_unique<T>();
  void refresh() { replace(m); }
  int get() { return read(m); }
};

int checkedNullable(std::unique_ptr<T> _Nullable &p) {
  if (!p)
    return 0;
  p->bump();
  return p->v;
}
// An rvalue reference and a const reference are not covered.
void sink(std::unique_ptr<T> &&p) { p.reset(); }
int peek(const std::unique_ptr<T> &p) { return p ? p->v : 0; }
void swapBoth(std::unique_ptr<T> &a, std::unique_ptr<T> &b) {
  std::swap(a, b);
  a.swap(b);
}
