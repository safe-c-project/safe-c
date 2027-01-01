// RUN: %clang_cc1 -fsyntax-only -triple arm64-apple-macosx -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s
// _Post(cond): the function proves cond at each of its returns, and a caller
// relies on it without a check (safe-c-lean/SafeC/Post.lean).

static int clamp_index(int x, int n) _Pre(n > 0)
    _Post(0 <= _Result && _Result < n) {
  if (x < 0)
    return 0;
  if (x >= n)
    return n - 1;
  return x;
}
static unsigned long smaller(unsigned long a, unsigned long b)
    _Post(_Result <= a && _Result <= b) {
  return a < b ? a : b;
}

// Accepted: the caller's index is proven from what the callee promises.
__bounds_proven int pick(int i) {
  int a[4] = {1, 2, 3, 4};
  return a[clamp_index(i, 4)];
}
__bounds_proven int head(const int *__counted_by(n) p, unsigned long n,
                         unsigned long want) {
  int s = 0;
  unsigned long m = smaller(want, n);
  for (unsigned long i = 0; i < m; i++)
    s += p[i];
  return s;
}
// A promise made from the promise of the function called.
static int twice(int x, int n) _Pre(n > 0) _Post(0 <= _Result && _Result < n) {
  return clamp_index(clamp_index(x, n), n);
}
// A call of itself is read by its promise, like any other call.
static int down(int x) _Post(_Result <= 0) {
  if (x <= 0)
    return x;
  return down(x - 1);
}
// Vouched for.
static int vouched(int x) _Post(0 <= _Result && _Result < 8) {
  __unsafe { return x & 7; }
}
int use(int x) { return twice(x, 3) + down(x) + vouched(x); }

// Refused: a return that doesn't prove it.
static int loose(int x, int n) _Post(_Result < n) { // expected-note 2 {{the '_Post' is here}}
  if (x < 0)
    return 0; // expected-error {{cannot prove '_Result < n', which 'loose' promises of every result}}
  if (x >= n) // with no '_Pre(n > 0)', 'n - 1' is not known to stay below n
    return n - 1; // expected-error {{cannot prove '_Result < n', which 'loose' promises of every result}}
  return x;
}
static int low(int x) _Post(0 <= _Result) { // expected-note {{the '_Post' is here}}
  return x; // expected-error {{cannot prove '0 <= _Result', which 'low' promises of every result}}
}
// The value returned is the one converted to the result type: 300 gives 44.
static unsigned char narrow(int x) _Post(_Result >= x) { // expected-note {{the '_Post' is here}}
  return x; // expected-error {{cannot prove '_Result >= x', which 'narrow' promises of every result}}
}
static unsigned wraps(unsigned x) _Post(_Result > x) { // expected-note {{the '_Post' is here}}
  return x + 1; // expected-error {{cannot prove '_Result > x', which 'wraps' promises of every result}}
}
// Callers read a parameter with the value they passed.
static int bump(int n) _Post(_Result <= n) {
  n = n + 1; // expected-error {{parameter 'n' is in the '_Post' of 'bump', which callers read with the value they passed}}
  return n;
}
static void set(int *p);
static int through(int n) _Post(_Result <= n) {
  set(&n); // expected-error {{parameter 'n' is in the '_Post' of 'through'}}
  return n;
}
static int counted(int n) _Post(_Result <= n) {
  return n++; // expected-error {{parameter 'n' is in the '_Post' of 'counted'}}
}
// A change in '__unsafe' code leaves the parameter unknown all the same.
static int hidden(int n) _Post(_Result < n) { // expected-note {{the '_Post' is here}}
  __unsafe { n = 100; }
  return n - 1; // expected-error {{cannot prove '_Result < n', which 'hidden' promises of every result}}
}
// A caller gets only what is promised.
__bounds_proven int weak(int i) {
  int a[4] = {1, 2, 3, 4};
  return a[clamp_index(i, 5)]; // expected-error {{Safe C cannot prove}} expected-note {{check it first}}
}
__bounds_proven int through_pointer(int (*f)(int, int), int i) {
  int a[4] = {1, 2, 3, 4};
  return a[f(i, 4)]; // expected-error {{Safe C cannot prove}} expected-note {{check it first}}
}

// Refused: what a '_Post' can say.
static const int *ptr(const int *p) _Post(_Result > 0); // expected-error {{a '_Post' is only on a function that returns an integer}}
static void nothing(int n) _Post(n > 0); // expected-error {{a '_Post' is only on a function that returns an integer}}
static int either(int x) _Post(_Result < 0 || _Result > 0); // expected-error {{cannot be in a '_Post'}}
static int three(int a, int b) _Post(_Result < a + b); // expected-error {{each comparison in a '_Post' may relate at most two of '_Result' and the parameters}}
static int before(int n) _Pre(_Result < n); // expected-error {{cannot be in a '_Pre'}}
int outside(void) { return _Result; } // expected-error {{'_Result' is only used in a '_Post'}}

// The first declaration is the one callers read.
int shared(int n) _Post(_Result <= n);
int shared(int n) _Post(_Result < n); // expected-error {{this '_Post' differs from the first declaration of 'shared'}}
int shared(int n) { return n; }
int later(int n);
int later(int n) _Post(_Result < n); // expected-error {{this '_Post' differs from the first declaration of 'later'}}

// A result passed straight to a function with a '_Pre'.
__bounds_proven static int at(const int *__counted_by(n) p, int n, int i)
    _Pre(0 <= i && i < n) { // expected-note {{the '_Pre' is here}}
  return p[i];
}
int direct(int x) {
  int a[4] = {1, 2, 3, 4};
  return at(a, 4, clamp_index(x, 4));
}
int direct_weak(int x) {
  int a[4] = {1, 2, 3, 4};
  return at(a, 4, clamp_index(x, 5)); // expected-error {{cannot prove}} expected-note {{check it first}}
}
