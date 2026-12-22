// A struct or array that holds pointers starts with garbage in them unless it
// has an initializer, and malloc's memory does too. Safe C's own builds zero
// both, but a file checked with -fsyntax-only is built by a compiler that does
// not, so each is an error in both modes.
// RUN: %clang_cc1 -mllvm -safe-c-redeclared=false -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s
typedef __SIZE_TYPE__ size_t;
void *_Nullable __sized_by_or_null(n) malloc(size_t n);
void *_Nullable __sized_by_or_null(n * m) calloc(size_t n, size_t m);
void free(void *_Owned _Nullable);
struct buf { char *_Owned _Nullable data; size_t len; };
struct two { int n; struct buf in[2]; };
struct plain { int a; _Bool b; char c[4]; };
struct run { int x; };
struct _Private handle { struct run *_Nullable run; int result; };
void fill(struct buf *b);
void fill_two(struct two *t);
void fill_plain(struct plain *p);

void locals(int c) {
  struct buf a; // expected-error {{'struct buf' holds pointers and has no initializer, so they start as garbage; write '= {0}' or set them there}}
  fill(&a);
  struct buf b[2]; // expected-error {{holds pointers and has no initializer}}
  fill(&b[0]);
  struct two t; // expected-error {{'struct two' holds pointers and has no initializer}}
  fill_two(&t);
  struct buf p; // expected-error {{holds pointers and has no initializer}}
  if (c)
    p.data = 0;
  fill(&p);
  char *_Nullable q[4]; // expected-error {{holds pointers and has no initializer}}
  (void)q;
  struct handle h; // expected-error {{'struct handle' holds pointers and has no initializer, so they start as garbage; write '= {}' or set them there}}
  (void)h;
}
void heap(void) {
  struct buf *_Owned _Nullable a = malloc(sizeof(struct buf)); // expected-error {{'struct buf' holds pointers, and 'malloc' does not zero the memory it returns, so they start as garbage; use 'calloc'}}
  free(a);
}
// These are fine: an initializer, calloc, or no pointer inside.
void ok(void) {
  struct buf a = {0};
  fill(&a);
  struct handle h = {};
  (void)h;
  struct plain p;
  fill_plain(&p);
  int n[8];
  (void)n;
  struct buf *_Owned _Nullable b = calloc(1, sizeof(struct buf));
  free(b);
  struct plain *_Owned _Nullable m = malloc(sizeof(struct plain));
  free(m);
  __builtin_va_list ap;
  (void)ap;
}
