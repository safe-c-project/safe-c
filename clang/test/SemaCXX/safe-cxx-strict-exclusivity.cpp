// Safe C++ exclusivity follows Rust: while a mutable borrow is used later, any
// other access to what it borrows ends it; while a const borrow is used later,
// any non-const access ends it.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify=strict,base %t/use.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify=strict %t/gaps.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify %t/iter.cpp

//--- sys/vector
#pragma clang system_header
#define _LIBCPP_VERSION 210000
namespace std {
inline namespace __1 {
using size_t = decltype(sizeof(0));
template <class T> struct [[gsl::Owner]] vector {
  vector();
  ~vector();
  T &operator[](size_t);
  const T &operator[](size_t) const;
  size_t size() const;
  void push_back(const T &);
  T *begin();
  T *end();
  const T *begin() const;
  const T *end() const;
};
} // namespace __1
} // namespace std

//--- use.cpp
#include <vector>

// v[1] = 7 is a mutable access to v while r is live; v.size() would be too.
std::size_t mutableBorrowThenRead(std::vector<int> &v) { // #mbr
  int &r = v[0];
  v[1] = 7; // strict-note {{this call may move or free what 'v' holds}}
  std::size_t n = v.size();
  r = 5; // strict-error@#mbr {{'r' points into 'v'}} strict-note {{'r' is used here}}
  return n;
}

int constBorrowThenWrite(std::vector<int> &v) { // #cbw
  const int &c = v[0];
  v[1] = 7; // strict-note {{this call may move or free what 'v' holds}}
  return c; // strict-error@#cbw {{'c' points into 'v'}} strict-note {{'c' is used here}}
}

// Both rules: push_back may move the elements.
int pushBack(std::vector<int> &v) { // base-error {{'r' points into 'v'}}
  int &r = v[0];
  v.push_back(1); // base-note {{this call may move or free what 'v' holds}}
  return r; // base-note {{'r' is used here}}
}

std::size_t borrowNotUsedAfter(std::vector<int> &v) {
  int &r = v[0];
  r = 5;
  v[1] = 7;
  return v.size();
}

int constBorrowThenRead(const std::vector<int> &v) {
  const int &c = v[0];
  std::size_t n = v.size();
  return c + (int)n;
}

// Fields reached through a borrow are accesses through that borrow.
struct S {
  int a{};
  int b{};
};
void throughTheBorrow(std::vector<S> &v) {
  S &e = v[0];
  e.a = 1;
  e.b = e.a;
}

//--- gaps.cpp
// Each case notes what Rust does with the same code. base-no-diagnostics
#include <vector>
struct S {
  int a{};
  int b{};
};
void takeRef(int &);

// A reference alias of a parameter is a borrow of its own. Rust:
// `let w = &mut *v; v[1] = 7; w[0] = 2;` is refused.
void paramAlias(std::vector<int> &v) { // #pa
  std::vector<int> &w = v; // strict-error@#pa {{'w' points into 'v'}}
  v[1] = 7; // strict-note {{this call may move or free what 'v' holds}}
  w[0] = 2; // strict-note {{'w' is used here}}
}
void paramIntAlias(int &x) { // #pia
  int &r = x; // strict-error@#pia {{'r' points into 'x'}}
  x = 1; // strict-note {{this call may move or free what 'x' holds}}
  r = 2; // strict-note {{'r' is used here}}
}
// Rust: `let a = &mut *x; let b = &mut *a; *a = 1; *b = 2;` is refused.
void refOfRef(int &x) { // #ror
  int &a = x;
  int &b = a; // strict-error@#ror {{'b' points into 'x'}}
  a = 1; // strict-note {{this call may move or free what 'x' holds}}
  b = 2; // strict-note {{'b' is used here}}
}
// Rust accepts the reborrow used first, then the owner.
void reborrowThenOwner(int &x) {
  int &r = x;
  r = 1;
  x = 2;
}
// Writing one element while a borrow of another is live: Rust's IndexMut
// borrows all of `v`, so `let r = &mut v[0]; v[1] = 7; *r = 2;` is refused.
void paramElemWrite(std::vector<int> &v) { // #pew
  int &r = v[0]; // strict-error@#pew {{'r' points into 'v'}}
  v[1] = 7; // strict-note {{this call may move or free what 'v' holds}}
  r = 2; // strict-note {{'r' is used here}}
}

// Every kind of access counts. Rust refuses each of these.
void compound() {
  int x = 0;
  int &r = x; // strict-error {{'r' points into 'x'}}
  x += 1; // strict-note {{this call may move or free what 'x' holds}}
  r = 2; // strict-note {{'r' is used here}}
}
void increment() {
  int x = 0;
  int &r = x; // strict-error {{'r' points into 'x'}}
  ++x; // strict-note {{this call may move or free what 'x' holds}}
  r = 2; // strict-note {{'r' is used here}}
}
void member() {
  S s;
  int &a = s.a; // strict-error {{'a' points into 's'}}
  s.a = 1; // strict-note {{this call may move or free what 's' holds}}
  a = 2; // strict-note {{'a' is used here}}
}
void wholeAfterField() {
  S s;
  int &a = s.a; // strict-error {{'a' points into 's'}}
  S t = s; // strict-note {{this call may move or free what 's' holds}}
  a = 2; // strict-note {{'a' is used here}}
  (void)t;
}
void passByRef() {
  int x = 0;
  int &r = x; // strict-error {{'r' points into 'x'}}
  takeRef(x); // strict-note {{this call may move or free what 'x' holds}}
  r = 2; // strict-note {{'r' is used here}}
}
// Binding b is itself a mutable access to x while a is live.
void twoRefs() {
  int x = 0;
  int &a = x; // strict-error {{'a' points into 'x'}}
  int &b = x; // strict-note {{'x' is destroyed here}} strict-error {{'b' points into 'x'}}
  a = 1; // strict-note {{'a' is used here}} strict-note {{this call may move or free what 'x' holds}}
  b = 2; // strict-note {{'b' is used here}}
}
// Rust: `for e in v.iter_mut()` while `r` is live is refused.
void rangeFor(std::vector<int> &v) { // #rf
  int &r = v[0]; // strict-error@#rf {{'r' points into 'v'}}
  for (int &e : v) // strict-note {{'v' is destroyed here}}
    e = 1;
  r = 2; // strict-note {{'r' is used here}}
}
// A closure that writes x borrows it mutably, one that reads it shares it:
// either way Rust refuses writing x before the closure's last call.
void lambdaWrites() {
  int x = 0;
  auto f = [&] { x = 1; }; // strict-error {{'f' points into 'x'}}
  x = 2; // strict-note {{this call may move or free what 'x' holds}}
  f(); // strict-note {{'f' is used here}}
}
void lambdaReads() {
  int x = 0;
  auto f = [&] { return x; }; // strict-error {{'f' points into 'x'}}
  x = 2; // strict-note {{this call may move or free what 'x' holds}}
  f(); // strict-note {{'f' is used here}}
}
// Rust accepts reading x while a closure that only reads it is live.
int lambdaReadsShared() {
  int x = 0;
  auto f = [&] { return x; };
  int y = x;
  return f() + y;
}
void structuredBinding() {
  S s;
  auto &[a, b] = s; // strict-error {{'a' points into 's'}}
  s.a = 1; // strict-note {{this call may move or free what 's' holds}}
  a = 2; // strict-note {{'a' is used here}}
}
// Rust: disjoint fields are separate places.
void disjointFields() {
  S s;
  int &a = s.a;
  s.b = 1;
  a = 2;
}

// Mutability is per borrow, not per holder: P holds a shared borrow of its
// first argument and a mutable one of its second, as a Rust struct with a
// `&'a i32` and a `&'b mut i32` field does.
class P {
  const int &c_;
  int &m_;

public:
  P(const int &c [[clang::lifetimebound]], int &m [[clang::lifetimebound]])
      : c_(c), m_(m) {}
  int c() const { return c_; }
  void setM(int v) const { m_ = v; }
};
// Rust accepts reading x while p shares it.
int mixedHolder() {
  int x = 1, y = 2;
  P p(x, y);
  int z = x;
  p.setM(3);
  return p.c() + z;
}
// Rust refuses writing x while p shares it, and reading y while p has it.
int mixedHolderWriteShared() {
  int x = 1, y = 2;
  P p(x, y); // strict-error {{'p' points into 'x'}}
  x = 5; // strict-note {{this call may move or free what 'x' holds}}
  return p.c(); // strict-note {{'p' is used here}}
}
int mixedHolderReadMutable() {
  int x = 1, y = 2;
  P p(x, y); // strict-error {{'p' points into 'y'}}
  int z = y; // strict-note {{this call may move or free what 'y' holds}}
  p.setM(3); // strict-note {{'p' is used here}}
  return z;
}

// A range-for element is reached through the loop's borrow: Rust accepts
// `for e in v.iter_mut() { *e += 1; let y = *e; }`, and reading v in a loop
// that only reads it (`for e in &v { v.len(); }`).
void rangeForElement(std::vector<int> &v) {
  for (int &e : v) {
    e += 1;
    int y = e;
    (void)y;
  }
}
int rangeForRead(std::vector<int> &v) {
  int s = 0;
  for (int e : v)
    s += e + (int)v.size();
  return s;
}

// Two-phase borrows: Rust accepts `v.push(v.len())` and `v.push(v[0])`.
void twoPhaseParam(std::vector<int> &v) { v.push_back(v.size()); }
void twoPhaseLocal() {
  std::vector<int> v;
  v.push_back(v.size());
  v.push_back(v[0]);
}
struct Bag {
  std::vector<int> items;
};
void twoPhaseMember(Bag &b) { b.items.push_back(b.items.size()); }
void twoPhaseAlias(std::vector<int> &v) {
  std::vector<int> &r = v;
  r.push_back(r.size());
}
// Reading a field of an element reads the element (Index, not IndexMut):
// Rust accepts `find(&e[h].key, e[h].hash)`.
struct Entry {
  int key{};
  int hash{};
};
int find(const int &key, int hash);
int fieldsOfElements(std::vector<Entry> &e, int h) {
  return find(e[h].key, e[h].hash);
}

//--- sys/iter
#pragma clang system_header
#define _LIBCPP_VERSION 210000
namespace std {
inline namespace __1 {
using size_t = decltype(sizeof(0));
template <class P> struct __bounded_iter;
template <class T> struct __bounded_iter<T *> {
  using iterator_category = int;
  using reference = T &;
  T &operator*() const;
  __bounded_iter &operator++();
  bool operator!=(const __bounded_iter &) const;
};
template <class T> struct [[gsl::Owner]] vector {
  using iterator = __bounded_iter<T *>;
  vector();
  ~vector();
  iterator begin();
  iterator end();
  size_t size() const;
  bool empty() const;
  size_t capacity() const;
  T &operator[](size_t i);
  void push_back(const T &);
  void clear();
};
template <class I> void sort(I first, I last);
template <class I, class T> I find(I first, I last, const T &v);
} // namespace __1
} // namespace std

//--- iter.cpp
#include <iter>

// A begin/end pair of one object passed as one range is one borrow, as
// Rust's `v[..].sort()` is.
void sortParam(std::vector<int> &v) { std::sort(v.begin(), v.end()); }
void sortLocal() {
  std::vector<int> vec1;
  std::sort(vec1.begin(), vec1.end());
}
void sortAdl(std::vector<int> &v) { sort(v.begin(), v.end()); }

// The loop's element reference reborrows the loop's iterator, so a call
// through it is not an access to the range: Rust accepts
// `for row in v.iter_mut() { row.push(0) }`.
using Row = std::vector<int>;
struct Grid {
  std::vector<Row> rows;
  std::vector<Row>::iterator begin() { return rows.begin(); }
  std::vector<Row>::iterator end() { return rows.end(); }
  void add(const Row &r) { rows.push_back(r); }
};
void growWrapped(Grid &g) {
  for (Row &row : g)
    row.push_back(0);
}
void growLocal() {
  std::vector<Row> vec;
  for (Row &row : vec)
    row.push_back(0);
}
// Changing the range itself in the loop is still refused.
void pushWhileLooping(std::vector<int> &vec) { // expected-error {{the range-for loop's iterator points into 'vec'}}
  for (auto &s : vec) // expected-note {{the range-for loop's iterator is used here}}
    vec.push_back(s); // expected-note {{this call may move or free what 'vec' holds}}
}
void pushWrappedWhileLooping(Grid &g) { // expected-error {{the range-for loop's iterator points into 'g'}}
  for (Row &row : g) // expected-note {{the range-for loop's iterator is used here}}
    g.add(Row()); // expected-note {{this call may move or free what 'g' holds}}
}

// end(), cend(), size(), empty() and capacity() of a library container read
// no element and never reallocate: they do not conflict with a live borrow.
int findOrZero(std::vector<int> &v) {
  auto it = std::find(v.begin(), v.end(), 5);
  return it != v.end() ? *it : 0;
}
int sizeWhileBorrowed(std::vector<int> &v) {
  int &r = v[0];
  int n = (int)v.size() + (int)v.capacity() + (v.empty() ? 1 : 0);
  r = n;
  return r;
}
// Anything else is still an access, and their results are still borrows.
int pushWhileFound(std::vector<int> &v) { // #pwf
  auto it = std::find(v.begin(), v.end(), 5); // expected-error@#pwf {{}}
  v.push_back(1); // expected-note {{}}
  return *it; // expected-note {{}}
}
int writeWhileFound(std::vector<int> &v) { // #wwf
  auto it = std::find(v.begin(), v.end(), 5); // expected-error@#wwf {{}}
  v[1] = 5; // expected-note {{}}
  return *it; // expected-note {{}}
}
int clearWhileFound(std::vector<int> &v) { // #cwf
  auto it = std::find(v.begin(), v.end(), 5); // expected-error@#cwf {{}}
  v.clear(); // expected-note {{}}
  return *it; // expected-note {{}}
}
void useIter(std::vector<int>::iterator);
void endThenPush(std::vector<int> &v) { // #etp
  auto e = v.end(); // expected-error@#etp {{}}
  v.push_back(1); // expected-note {{}}
  useIter(e); // expected-note {{}}
}
bool endThenClear(std::vector<int> &v) { // #etc
  auto it = v.begin(); // expected-error@#etc 2 {{}}
  auto e = v.end();
  v.clear(); // expected-note 2 {{}}
  return it != e; // expected-note 2 {{}}
}
bool compareAfterPush(std::vector<int> &v) { // #cap
  auto it = v.begin(); // expected-error@#cap {{}}
  v.push_back(1); // expected-note {{}}
  return it != v.end(); // expected-note {{}}
}
int derefEnd(std::vector<int> &v) { return *v.end(); }
// Only the library's containers: a class of one's own with an end() or
// size() gets no pass.
struct Bag {
  int a{};
  int &first() { return a; }
  int *end();
  int size();
};
int ownEnd(Bag &b) { // #oe
  int &r = b.first(); // expected-error@#oe {{}}
  b.end(); // expected-note {{}}
  return r; // expected-note {{}}
}
int ownSize(Bag &b) { // #os
  int &r = b.first(); // expected-error@#os {{}}
  int n = b.size(); // expected-note {{}}
  return r + n; // expected-note {{}}
}
