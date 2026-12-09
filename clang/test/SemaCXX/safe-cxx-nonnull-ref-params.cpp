// A smart pointer taken by non-const reference (std::unique_ptr<T> &p) is
// non-null, like a non-null member: it holds an object on entry, and the
// function may replace the object but not empty the pointer, so the caller
// may keep using its argument. std::unique_ptr<T> _Nullable &p may be
// emptied, and the caller checks its argument again after the call.

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-smart-ptr -verify %s

#include <memory>

struct T {
  int v = 0;
  void bump() { ++v; }
};

// The hole: steal empties the caller's pointer, which then reads null.
void steal(std::unique_ptr<int> &p) {
  auto q = std::move(p); // expected-error {{moving out of non-null reference parameter 'p' is not allowed in Safe C++}}
}
int via_ref() {
  auto p = std::make_unique<int>(1);
  steal(p);
  return *p;
}

void emptying(std::unique_ptr<T> &p, std::shared_ptr<T> &s,
              std::unique_ptr<T> q) {
  p.reset(); // expected-error {{resetting non-null reference parameter 'p' is not allowed in Safe C++}}
  T *raw = p.release(); // expected-error {{releasing non-null reference parameter 'p' is not allowed in Safe C++}}
  p = nullptr; // expected-error {{assigning a value that may be null to non-null reference parameter 'p' is not allowed in Safe C++}}
  s = {}; // expected-error {{assigning a value that may be null to non-null reference parameter 's' is not allowed in Safe C++}}
  std::exchange(p, nullptr); // expected-error {{std::exchange of non-null reference parameter 'p' with a value that may be null is not allowed in Safe C++}}
  p.swap(q); // expected-error {{swapping non-null reference parameter 'p' with a value that may be null is not allowed in Safe C++}}
}

void mayEmpty(std::unique_ptr<T> _Nullable &p) { p.reset(); }
void passOn(std::unique_ptr<T> &p) {
  mayEmpty(p); // expected-error {{passing non-null reference parameter 'p' to _Nullable reference parameter 'p', which may empty it is not allowed in Safe C++}}
}

// The caller of a _Nullable parameter checks again.
int afterNullable() {
  auto p = std::make_unique<T>();
  mayEmpty(p);
  return p->v; // expected-error {{dereferencing 'p', which may be null here is not allowed in Safe C++}}
}

// The caller of a non-null parameter passes an object.
void use(std::unique_ptr<T> &p) { p->bump(); }
void passEmpty() {
  std::unique_ptr<T> p;
  use(p); // expected-error {{passing a smart pointer that may be null to non-null reference parameter 'p' is not allowed in Safe C++}}
}

// Methods, lambdas and templates take the same rule.
struct Holder {
  void take(std::unique_ptr<T> &p) {
    p.reset(); // expected-error {{resetting non-null reference parameter 'p' is not allowed in Safe C++}}
  }
};
void lambda() {
  auto f = [](std::unique_ptr<T> &p) {
    p.reset(); // expected-error {{resetting non-null reference parameter 'p' is not allowed in Safe C++}}
  };
  auto p = std::make_unique<T>();
  f(p);
}
template <class U> void tmpl(std::unique_ptr<U> &p) {
  p.reset(); // expected-error {{resetting non-null reference parameter 'p' is not allowed in Safe C++}}
}
void instantiate() {
  auto p = std::make_unique<T>();
  tmpl(p); // expected-note {{in instantiation of function template specialization}}
}

// Through a typedef, a generic lambda and a local reference.
using UP = std::unique_ptr<T>;
void viaTypedef(UP &p) {
  p.reset(); // expected-error {{resetting non-null reference parameter 'p' is not allowed in Safe C++}}
}
void genericLambda() {
  auto f = [](auto &p) {
    p.reset(); // expected-error {{resetting non-null reference parameter 'p' is not allowed in Safe C++}}
  };
  auto p = std::make_unique<T>();
  f(p); // expected-note {{in instantiation of function template specialization}}
}
void localRef(std::unique_ptr<T> &p) {
  auto &r = p; // expected-error {{a non-const reference to non-null reference parameter 'p' is not allowed in Safe C++}}
  r.reset();
}
std::unique_ptr<T> moveOut(std::unique_ptr<T> &p) {
  return std::move(p); // expected-error {{moving out of non-null reference parameter 'p' is not allowed in Safe C++}}
}

// A _Nullable reference parameter is checked before use, in the callee too.
int unchecked(std::unique_ptr<T> _Nullable &p) {
  return p->v; // expected-error {{dereferencing _Nullable parameter 'p' without checking it is not allowed in Safe C++}}
}
struct Owner {
  std::unique_ptr<T> m = std::make_unique<T>();
  void emptyMember() {
    mayEmpty(m); // expected-error {{passing non-null member 'm' to _Nullable reference parameter 'p', which may empty it is not allowed in Safe C++}}
  }
};
