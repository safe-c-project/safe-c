// What a non-null smart pointer member allows (see
// safe-cxx-nonnull-members.cpp for what it refuses).

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-smart-ptr -verify %s
// expected-no-diagnostics

#include <memory>

struct T {
  int v = 0;
  void bump() { ++v; }
};

std::unique_ptr<T> _Nonnull makeT(bool c) {
  auto p = std::make_unique<T>();
  if (c)
    p->bump();
  return p;
}

struct Box {
  std::unique_ptr<T> p = std::make_unique<T>();
  std::shared_ptr<T> s;
  std::unique_ptr<T> _Nullable n;

  Box() : s(std::make_shared<T>()) {}
  explicit Box(int) : p(makeT(true)), s(std::make_shared<T>()) {}
  explicit Box(std::unique_ptr<T> q) : s(std::make_shared<T>()) {
    if (q)
      p = std::move(q);
  }

  int get() { return p->v + s->v + (*p).v; }
  void replace() {
    p = std::make_unique<T>();
    s = std::make_shared<T>();
  }
  std::unique_ptr<T> take() { return std::exchange(p, std::make_unique<T>()); }
  void swapWith(Box &o) {
    p.swap(o.p);
    std::swap(s, o.s);
  }
  void fromLocal() {
    auto q = std::make_unique<T>();
    q->bump();
    p = std::move(q);
  }
  void fromChecked(std::unique_ptr<T> q) {
    if (!q)
      return;
    p = std::move(q);
  }
  void copyShared(const Box &o) { s = o.s; }
  std::shared_ptr<T> share() const { return s; }
  const std::unique_ptr<T> &view() const { return p; }
  T *raw() { return p.get(); }

  void readOnly() const {}
  int useN() {
    if (n)
      return n->v;
    return 0;
  }
  int useNAfterConstCall() {
    if (!n)
      return 0;
    readOnly();
    return n->v + (*n).v + n.get()->v;
  }
  int useNCompare() {
    if (n != nullptr)
      return n->v;
    return 0;
  }
  int useNBound() {
    if (!n)
      return 0;
    T &t = *n;
    t.bump();
    t.bump();
    return t.v;
  }
  void setN() {
    n = std::make_unique<T>();
    n->bump();
  }
  void clearN() { n.reset(); }
  std::unique_ptr<T> _Nullable takeN() { return std::move(n); }
};

int lockChecked(std::weak_ptr<T> w) {
  auto sp = w.lock();
  if (!sp)
    return 0;
  return sp->v;
}

// The shape of RE2::Set's move constructor: move the source's members out,
// then leave it empty for its destructor.
struct Set {
  std::unique_ptr<T> prog = std::make_unique<T>();
  int size = 0;
  Set() = default;
  Set(Set &&o) : prog(std::move(o.prog)), size(o.size) {
    o.size = 0;
    o.prog.reset();
  }
  Set &operator=(Set &&) = default;
  ~Set() {
    if (prog)
      prog->bump();
  }
  std::unique_ptr<T> release() && { return std::move(prog); }
};

void moveLocal() {
  Set a;
  Set b = std::move(a);
  b.size = 1;
}
void moveRvalueRef(Set &&r) { Set x = std::move(r); }

struct Base {
  std::unique_ptr<T> b = std::make_unique<T>();
  Base() = default;
  Base(Base &&) = default;
};
struct Derived : Base {
  std::unique_ptr<T> d = std::make_unique<T>();
  Derived() = default;
  Derived(Derived &&o) : Base(std::move(o)), d(std::move(o.d)) {}
};

struct Agg {
  std::unique_ptr<T> p;
  int n = 0;
};
Agg makeAgg() { return Agg{std::make_unique<T>(), 1}; }

struct Defaulted {
  std::unique_ptr<T> p = std::make_unique<T>();
  std::shared_ptr<T> s = std::make_shared<T>();
};
int useDefaulted() {
  Defaulted d;
  Defaulted e = std::move(d);
  return e.p->v;
}

// A const member cannot be reset, so binding it to a const reference (here
// through a conditional) is a read.
struct Consts {
  const std::shared_ptr<T> t = std::make_shared<T>();
  const std::shared_ptr<T> f = std::make_shared<T>();
};
const Consts &consts();
struct UsesConsts {
  std::shared_ptr<T> p;
  explicit UsesConsts(bool c) : p(c ? consts().t : consts().f) {}
};
