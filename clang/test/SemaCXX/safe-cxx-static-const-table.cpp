// A static const table may point at other static const tables, string
// literals or null: what it reaches lives forever and never changes.

// RUN: %clang_cc1 -std=c++20 -fsafe-cxx -fsyntax-only -Wno-array-bounds -verify %s

struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char *name = nullptr;
  const R *r = nullptr;
  int n = 0;
  const R *first() const { return r; }
};

static const R Greek[] = {{880, 883}, {885, 887}};
const G groups[] = {{"Greek", Greek, 2}, {"None", nullptr, 0}};
constexpr G one = {"Greek", Greek, 2};
// A declaration alone may name a definition in an unchecked file.
extern const G later[]; // expected-error {{a static or global that holds a reference, pointer, view or iterator}}
struct S { static const G member[]; }; // expected-error {{a static or global that holds a reference, pointer, view or iterator}}
const G S::member[] = {{"x", Greek, 2}};

int rows(int i) { return groups[i].n + groups[1].first()->hi + one.n; }
int pastEnd() { return groups[2].n; } // expected-error {{a constant index outside the table}}

static R mutableRanges[] = {{1, 2}}; // expected-error {{a mutable global or static variable}}
const G toMutable[] = {{"m", mutableRanges, 1}}; // expected-error {{a static that holds a pointer or reference to something other than a static const table, a string literal or null}}

const G onePast[] = {{"e", Greek + 2, 0}}; // expected-error {{pointer arithmetic}} \
                                          // expected-error {{a static that holds a pointer or reference to something other than a static const table}}

static const R *const ptrToConst = Greek;
const R *const *const ptrToPtr = &ptrToConst; // expected-error {{taking the address of an object}}

G notConst[] = {{"g", Greek, 2}}; // expected-error {{a static or global that holds a reference, pointer, view or iterator}} \
                                  // expected-error {{a mutable global or static variable}}

thread_local const G perThread = {"t", Greek, 2}; // expected-error {{a static or global that holds a reference, pointer, view or iterator}}

struct T { int x = 0; };
// A reference global is refused as a mutable global already.
const T &temp = T{}; // expected-error {{a static that holds a pointer or reference to something other than a static const table}} \
                     // expected-error {{a mutable global or static variable}}

int readLater() { return later[0].n; } // expected-error {{indexing a C array or raw pointer}}
