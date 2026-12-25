// A smart pointer parameter taken by value holds an object on entry. Once the
// function empties it (reset(), release(), = nullptr), a dereference is
// refused until it is checked or given a new value, as for a local.

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-smart-ptr -verify %s

#include <memory>

struct T {
  int v = 0;
};

int after_reset(std::unique_ptr<T> p) {
  if (p->v > 3) {
    p.reset();
    return p->v; // expected-error {{dereferencing 'p', which may be null here is not allowed in Safe C++}}
  }
  return p->v;
}
int after_nullptr(std::unique_ptr<T> p) {
  p = nullptr;
  return p->v; // expected-error {{dereferencing 'p', which may be null here}}
}
int after_release(std::unique_ptr<T> p, std::unique_ptr<T> q) {
  p.swap(q);
  int n = p->v;
  p = std::move(q);
  return n;
}
int in_lambda() {
  auto g = [](std::unique_ptr<T> p) {
    p.reset();
    return p->v; // expected-error {{dereferencing 'p', which may be null here}}
  };
  return g(std::make_unique<T>());
}

int allowed(std::unique_ptr<T> p, std::unique_ptr<T> q, bool b) {
  int n = p->v;
  if (b) {
    p.reset();
    return q->v;
  }
  n += p->v;
  p.reset();
  if (p)
    n += p->v;
  p = std::make_unique<T>();
  return n + p->v;
}
