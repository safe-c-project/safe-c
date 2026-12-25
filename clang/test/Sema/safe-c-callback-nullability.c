// A call through a pointer is checked against the pointer's type only, so a function that can't take null, or that may
// return it, is stored only in a pointer whose type says so.
// RUN: %clang_cc1 -fsafe-c -fsyntax-only -verify %s

typedef int (*takes_null)(const int *_Nullable);
typedef int (*needs_value)(const int *);
typedef const int *_Nullable (*may_return_null)(void);
typedef const int *(*returns_value)(void);

static const int zero = 0;
static int reads(const int *p) { return *p; }
static int explicit_nonnull(const int *_Nonnull p) { return *p; }
static int tests(const int *_Nullable p) { return p ? *p : 0; }
static const int *_Nullable maybe(void) { return 0; }
static const int *always(void) { return &zero; }

int call(takes_null h);
int call_value(needs_value h);
int use(returns_value h);
int use_maybe(may_return_null h);

struct ops { takes_null h; };

void arguments(void) {
  call(reads);            // expected-error {{parameter 1 of this function can't be null, but 'takes_null' (aka 'int (*)(const int * _Nullable)') lets a caller pass null}}
  call(&reads);           // expected-error {{parameter 1 of this function can't be null}}
  call(explicit_nonnull); // expected-error {{parameter 1 of this function can't be null}}
  call(tests);
  call_value(reads);
  call_value(tests); // accepts more than it is given
}

void results(void) {
  use(maybe); // expected-error {{this function may return null, but 'returns_value' (aka 'const int *(*)(void)') says its result is never null}}
  use(always);
  use_maybe(maybe);
  use_maybe(always); // the caller tests it for nothing
}

takes_null other_ways(int c, needs_value v) {
  takes_null a = reads;           // expected-error {{can't be null}}
  a = reads;                      // expected-error {{can't be null}}
  a = v;                          // expected-error {{can't be null}}
  a = c ? reads : tests;          // expected-error {{can't be null}}
  struct ops o = {reads};         // expected-error {{can't be null}}
  struct ops d = {.h = reads};    // expected-error {{can't be null}}
  takes_null list[1] = {reads};   // expected-error {{can't be null}}
  (void)a; (void)o; (void)d; (void)list;
  return reads;                   // expected-error {{can't be null}}
}

// A cast stores the function in the new type as an assignment does. Sema checks
// it, since a file compiled without the ownership checker has no other rule
// for the cast.
int cast_then_call(void) {
  return ((takes_null)explicit_nonnull)(0); // expected-error {{parameter 1 of this function can't be null}}
}
takes_null cast_then_return(void) {
  needs_value n = explicit_nonnull;
  return (takes_null)n; // expected-error {{parameter 1 of this function can't be null}}
}
int cast_to_same(void) { return ((needs_value)explicit_nonnull)(&zero); }
