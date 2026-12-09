// A call to a [[clang::reinitializes]] method, or clear() on a std
// container, puts a moved-from local back into a known state, like an
// assignment does. Any other use before that stays an error.

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs/safe-cxx-reinit -verify %s

#include <vector>

struct Buf {
  unsigned n = 0;
  Buf() = default;
  Buf(Buf &&o) noexcept : n(o.n) { o.n = 0; }
  [[clang::reinitializes]] void reset() { n = 0; }
  [[clang::reinitializes]] void reinitWith(unsigned m) { n = m; }
  void add() { ++n; }
  unsigned size() const { return n; }
};

unsigned userReinit() {
  Buf b;
  Buf c = std::move(b);
  b.reset();
  b.add();
  return b.size() + c.size();
}

unsigned vectorClear() {
  std::vector<int> v;
  v.push_back(1);
  std::vector<int> w = std::move(v);
  v.clear();
  v.push_back(2);
  return v.size() + w.size();
}

unsigned clearInLoop() {
  std::vector<int> v, w;
  unsigned n = 0;
  for (int i = 0; i < 3; ++i) {
    w = std::move(v);
    v.clear();
    n += v.size() + w.size();
  }
  return n;
}

unsigned useBeforeReinit() {
  std::vector<int> v;
  std::vector<int> w = std::move(v); // expected-note {{moved from here}}
  v.push_back(2); // expected-error {{'v' is used after it was moved from}}
  v.clear();
  return v.size() + w.size();
}

unsigned sizeAfterMove() {
  Buf b;
  Buf c = std::move(b); // expected-note {{moved from here}}
  return b.size() + c.size(); // expected-error {{'b' is used after it was moved from}}
}

unsigned reinitOnOnePath(bool f) {
  std::vector<int> v;
  std::vector<int> w = std::move(v); // expected-note {{moved from here}}
  if (f)
    v.clear();
  return v.size() + w.size(); // expected-error {{'v' is used after it was moved from}}
}

unsigned reinitOtherObject() {
  std::vector<int> v, u;
  std::vector<int> w = std::move(v); // expected-note {{moved from here}}
  u.clear();
  return v.size() + u.size() + w.size(); // expected-error {{'v' is used after it was moved from}}
}

// The arguments of a reinitializing call are still uses.
unsigned reinitArgUsesMoved() {
  Buf b;
  Buf c = std::move(b); // expected-note {{moved from here}}
  b.reinitWith(b.size()); // expected-error {{'b' is used after it was moved from}}
  return b.size() + c.size();
}

// basic_ios::clear(state) takes a parameter: it does not empty the object.
int iosClearIsNotReinit() {
  std::basic_ios s;
  std::basic_ios t = std::move(s); // expected-note {{moved from here}}
  s.clear(); // expected-error {{'s' is used after it was moved from}}
  return s.rdstate() + t.rdstate();
}
