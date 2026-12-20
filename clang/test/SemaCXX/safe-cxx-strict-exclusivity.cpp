// Safe C++ exclusivity follows Rust: while a mutable borrow is used later, any
// other access to what it borrows ends it; while a const borrow is used later,
// any non-const access ends it.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify=strict,base %t/use.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify=strict %t/gaps.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify %t/iter.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify %t/infer.cpp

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

// v[1] = 7 is a mutable access to v while r is live; v.size() is not (it
// reads no element).
std::size_t mutableBorrowThenRead(std::vector<int> &v) {
  int &r = v[0]; // strict-note {{non-const borrow of 'v' occurs here}}
  v[1] = 7; // strict-error {{cannot use 'v' because 'r' borrows it as non-const}}
  std::size_t n = v.size();
  r = 5; // strict-note {{'r' is used later here}}
  return n;
}

int constBorrowThenWrite(std::vector<int> &v) {
  const int &c = v[0]; // strict-note {{const borrow of 'v' occurs here}}
  v[1] = 7; // strict-error {{cannot use 'v' as non-const because 'c' borrows it as const}}
  return c; // strict-note {{'c' is used later here}}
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
void paramAlias(std::vector<int> &v) {
  std::vector<int> &w = v; // strict-note {{non-const borrow of 'v' occurs here}}
  v[1] = 7; // strict-error {{cannot use 'v' because 'w' borrows it as non-const}}
  w[0] = 2; // strict-note {{'w' is used later here}}
}
void paramIntAlias(int &x) {
  int &r = x; // strict-note {{non-const borrow of 'x' occurs here}}
  x = 1; // strict-error {{cannot assign to 'x' because 'r' borrows it}}
  r = 2; // strict-note {{'r' is used later here}}
}
// Rust: `let a = &mut *x; let b = &mut *a; *a = 1; *b = 2;` is refused.
void refOfRef(int &x) {
  int &a = x;
  int &b = a; // strict-note {{non-const borrow of 'x' occurs here}}
  a = 1; // strict-error {{cannot assign to 'a' because 'b' borrows it}}
  b = 2; // strict-note {{'b' is used later here}}
}
// Rust accepts the reborrow used first, then the owner.
void reborrowThenOwner(int &x) {
  int &r = x;
  r = 1;
  x = 2;
}
// Writing one element while a borrow of another is live: Rust's IndexMut
// borrows all of `v`, so `let r = &mut v[0]; v[1] = 7; *r = 2;` is refused.
void paramElemWrite(std::vector<int> &v) {
  int &r = v[0]; // strict-note {{non-const borrow of 'v' occurs here}}
  v[1] = 7; // strict-error {{cannot use 'v' because 'r' borrows it as non-const}}
  r = 2; // strict-note {{'r' is used later here}}
}

// Every kind of access counts. Rust refuses each of these.
void compound() {
  int x = 0;
  int &r = x; // strict-note {{non-const borrow of 'x' occurs here}}
  x += 1; // strict-error {{cannot assign to 'x' because 'r' borrows it}}
  r = 2; // strict-note {{'r' is used later here}}
}
void increment() {
  int x = 0;
  int &r = x; // strict-note {{non-const borrow of 'x' occurs here}}
  ++x; // strict-error {{cannot assign to 'x' because 'r' borrows it}}
  r = 2; // strict-note {{'r' is used later here}}
}
void member() {
  S s;
  int &a = s.a; // strict-note {{non-const borrow of 's' occurs here}}
  s.a = 1; // strict-error {{cannot assign to 's.a' because 'a' borrows it}}
  a = 2; // strict-note {{'a' is used later here}}
}
void wholeAfterField() {
  S s;
  int &a = s.a; // strict-note {{non-const borrow of 's' occurs here}}
  S t = s; // strict-error {{cannot use 's' because 'a' borrows it as non-const}}
  a = 2; // strict-note {{'a' is used later here}}
  (void)t;
}
void passByRef() {
  int x = 0;
  int &r = x; // strict-note {{non-const borrow of 'x' occurs here}}
  takeRef(x); // strict-error {{cannot use 'x' because 'r' borrows it as non-const}}
  r = 2; // strict-note {{'r' is used later here}}
}
// Binding b is itself a mutable access to x while a is live.
void twoRefs() {
  int x = 0;
  int &a = x; // strict-note {{non-const borrow of 'x' occurs here}}
  int &b = x; // strict-error {{cannot borrow 'x' as non-const more than once at a time}}
  a = 1; // strict-note {{'a' is used later here}}
  b = 2;
}
// Rust: `for e in v.iter_mut()` while `r` is live is refused.
void rangeFor(std::vector<int> &v) {
  int &r = v[0]; // strict-note {{non-const borrow of 'v' occurs here}}
  for (int &e : v) // strict-error {{cannot borrow 'v' as non-const more than once at a time}}
    e = 1;
  r = 2; // strict-note {{'r' is used later here}}
}
// A closure that writes x borrows it mutably, one that reads it shares it:
// either way Rust refuses writing x before the closure's last call.
void lambdaWrites() {
  int x = 0;
  auto f = [&] { x = 1; }; // strict-note {{non-const borrow of 'x' occurs here}}
  x = 2; // strict-error {{cannot assign to 'x' because 'f' borrows it}}
  f(); // strict-note {{'f' is used later here}}
}
void lambdaReads() {
  int x = 0;
  auto f = [&] { return x; }; // strict-note {{const borrow of 'x' occurs here}}
  x = 2; // strict-error {{cannot assign to 'x' because 'f' borrows it}}
  f(); // strict-note {{'f' is used later here}}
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
  auto &[a, b] = s; // strict-note {{non-const borrow of 's' occurs here}}
  s.a = 1; // strict-error {{cannot assign to 's.a' because 'a' borrows it}}
  a = 2; // strict-note {{'a' is used later here}}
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
  P p(x, y); // strict-note {{const borrow of 'x' occurs here}}
  x = 5; // strict-error {{cannot assign to 'x' because 'p' borrows it}}
  return p.c(); // strict-note {{'p' is used later here}}
}
int mixedHolderReadMutable() {
  int x = 1, y = 2;
  P p(x, y); // strict-note {{non-const borrow of 'y' occurs here}}
  int z = y; // strict-error {{cannot use 'y' because 'p' borrows it as non-const}}
  p.setM(3); // strict-note {{'p' is used later here}}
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
template <class I, class P> bool any_of(I first, I last, P p);
template <class I, class P> long count_if(I first, I last, P p);
template <class T> const T &as_const(T &t [[clang::lifetimebound]]);
template <class... A> void println(const char *fmt, A &&...args);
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
void pushWhileLooping(std::vector<int> &vec) { // expected-error {{the range-for loop's iterator points into 'vec', which a later call may move or free before the range-for loop's iterator is used}}
  for (auto &s : vec) // expected-note {{the range-for loop's iterator is used here}}
    vec.push_back(s); // expected-note {{this call may move or free what 'vec' holds}}
}
void pushWrappedWhileLooping(Grid &g) { // expected-error {{the range-for loop's iterator points into 'g', which a later call may move or free before the range-for loop's iterator is used}}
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
int pushWhileFound(std::vector<int> &v) { // expected-error {{'it' points into 'v', which a later call may move or free before 'it' is used}}
  auto it = std::find(v.begin(), v.end(), 5);
  v.push_back(1); // expected-note {{this call may move or free what 'v' holds}}
  return *it; // expected-note {{'it' is used here}}
}
int writeWhileFound(std::vector<int> &v) {
  auto it = std::find(v.begin(), v.end(), 5); // expected-note {{const borrow of 'v' occurs here}}
  v[1] = 5; // expected-error {{cannot use 'v' as non-const because 'it' borrows it as const}}
  return *it; // expected-note {{'it' is used later here}}
}
int clearWhileFound(std::vector<int> &v) { // expected-error {{'it' points into 'v', which a later call may move or free before 'it' is used}}
  auto it = std::find(v.begin(), v.end(), 5);
  v.clear(); // expected-note {{this call may move or free what 'v' holds}}
  return *it; // expected-note {{'it' is used here}}
}
void useIter(std::vector<int>::iterator);
void endThenPush(std::vector<int> &v) { // expected-error {{'e' points into 'v', which a later call may move or free before 'e' is used}}
  auto e = v.end();
  v.push_back(1); // expected-note {{this call may move or free what 'v' holds}}
  useIter(e); // expected-note {{'e' is used here}}
}
bool endThenClear(std::vector<int> &v) { // expected-error {{'it' points into 'v', which a later call may move or free before 'it' is used}} expected-error {{'e' points into 'v', which a later call may move or free before 'e' is used}}
  auto it = v.begin();
  auto e = v.end();
  v.clear(); // expected-note {{this call may move or free what 'v' holds}} expected-note {{this call may move or free what 'v' holds}}
  return it != e; // expected-note {{'it' is used here}} expected-note {{'e' is used here}}
}
bool compareAfterPush(std::vector<int> &v) { // expected-error {{'it' points into 'v', which a later call may move or free before 'it' is used}}
  auto it = v.begin();
  v.push_back(1); // expected-note {{this call may move or free what 'v' holds}}
  return it != v.end(); // expected-note {{'it' is used here}}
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
int ownEnd(Bag &b) { // expected-error {{'r' points into 'b', which a later call may move or free before 'r' is used}}
  int &r = b.first();
  b.end(); // expected-note {{this call may move or free what 'b' holds}}
  return r; // expected-note {{'r' is used here}}
}
int ownSize(Bag &b) { // expected-error {{'r' points into 'b', which a later call may move or free before 'r' is used}}
  int &r = b.first();
  int n = b.size(); // expected-note {{this call may move or free what 'b' holds}}
  return r + n; // expected-note {{'r' is used here}}
}

//--- infer.cpp
#include <iter>
// A borrow taken through a non-const overload (v.begin(), v[i], a range-for
// over v) is const unless code writes through it, as Rust infers iter()
// over iter_mut() from use.
void use(int &);
template <class I> void touch(I it);
using Row = std::vector<int>;
bool anyEmpty(std::vector<Row> &v) {
  const int &r = v[0][0];
  bool e = std::any_of(v.begin(), v.end(), [](const Row &x) { return false; });
  return e && r == 0;
}
long countSame(std::vector<int> &v) {
  const int &r = v[0];
  return std::count_if(v.begin(), v.end(), [&](int x) { return x == r; });
}
int sumBeside(std::vector<int> &v) {
  const int &c = v[0];
  int total = 0;
  for (auto &x : v)
    total += x;
  return total + c;
}
void printBeside(std::vector<int> &v) {
  const int &c = v[0];
  std::println("{} {}", v[1], c);
}
int asConst(std::vector<int> &v) {
  const int &e = v[0];
  const std::vector<int> &w = std::as_const(v);
  return e + (int)w.size();
}
int readThroughFound(std::vector<int> &v) {
  auto it = std::find(v.begin(), v.end(), 3);
  int n = v[0];
  return it != v.end() ? *it + n : n;
}
int readBeside(std::vector<int> &v) {
  int &r = v[0];
  int n = v[1];
  return r + n;
}

// A write anywhere in the borrow's life makes it non-const.
int writeLater(std::vector<int> &v) {
  auto it = v.begin(); // expected-note {{non-const borrow of 'v' occurs here}}
  int n = v[1]; // expected-error {{cannot use 'v' because 'it' borrows it as non-const}}
  *it = 1; // expected-note {{'it' is used later here}}
  return n;
}
int writeRefLater(std::vector<int> &v) {
  int &r = v[0]; // expected-note {{non-const borrow of 'v' occurs here}}
  int n = v[1]; // expected-error {{cannot use 'v' because 'r' borrows it as non-const}}
  r = 3; // expected-note {{'r' is used later here}}
  return n;
}
// An inferred const iterator is still invalidated.
int pushWhileFoundConst(std::vector<int> &v) { // expected-error {{'it' points into 'v', which a later call may move or free before 'it' is used}}
  auto it = std::find(v.begin(), v.end(), 3);
  v.push_back(1); // expected-note {{this call may move or free what 'v' holds}}
  return *it; // expected-note {{'it' is used here}}
}
// sort, and any callee not on the read-only list, may write (here the range
// rule refuses the call as well).
int sortBeside(std::vector<int> &v) {
  const int &c = v[0]; // expected-note {{const borrow of 'v' occurs here}}
  auto it = v.begin(); // expected-error {{cannot use 'v' as non-const because 'c' borrows it as const}}
  std::sort(it, v.end()); // expected-error {{an iterator range that is not X.begin(), X.end() is not allowed}} expected-note {{pass the whole container}} expected-note {{or std::span(v).subspan(i, n)}}
  return c; // expected-note {{'c' is used later here}}
}
int userTemplateBeside(std::vector<int> &v) {
  const int &c = v[0]; // expected-note {{const borrow of 'v' occurs here}}
  auto it = v.begin(); // expected-error {{cannot use 'v' as non-const because 'c' borrows it as const}}
  touch(it);
  return c; // expected-note {{'c' is used later here}}
}
void twoOneWritten(std::vector<int> &v) {
  int &r = v[0]; // expected-note {{non-const borrow of 'v' occurs here}}
  int &s = v[1]; // expected-error {{cannot borrow 'v' as non-const more than once at a time}}
  use(r); // expected-note {{'r' is used later here}}
  s = 2;
}
struct Pos {
  std::vector<int>::iterator it;
};
// Storing a borrow in a field counts as a write; the view class rules
// refuse this one first.
int storedThenWrite(std::vector<int> &v) {
  Pos p;
  p.it = v.begin(); // expected-error {{changing what a view class borrows is not allowed}} expected-error {{reading a view class's borrow from outside is not allowed}} expected-note {{build a new one}} expected-note {{add a method that returns it}}
  v[0] = 5;
  return *p.it; // expected-error {{reading a view class's borrow from outside is not allowed}} expected-note {{add a method that returns it}}
}
// A call through a function pointer may write through its arguments.
void viaPointer(std::vector<int> &v, void (*f)(int &)) {
  int &r = v[1]; // expected-note {{non-const borrow of 'v' occurs here}}
  f(r);
  f(v[0]); // expected-error {{cannot use 'v' because 'r' borrows it as non-const}}
  use(r); // expected-note {{'r' is used later here}}
}
