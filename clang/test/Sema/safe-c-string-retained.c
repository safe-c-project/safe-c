// Under -fsafe-c a buffer passed where a terminated string is expected is
// checked for its terminator for the duration of the call; a callee that
// could keep the pointer would see the terminator erased later (audit
// finding 4 / the string hole), so the parameter must be noescape.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s
// RUN: %clang_cc1 -fsyntax-only -include safec.h -verify=plain %s
// plain-no-diagnostics

static _Thread_local char *_Nullable __null_terminated keep;
void retain(char *__null_terminated s) { keep = s; }
int length(const char *__null_terminated s __attribute__((noescape)));

void f(void) {
  char buf[8] = "abc";
  retain(buf); // expected-error {{'s' may keep the pointer, and a later write to the buffer could erase the terminator; annotate 's' '_Noescape'}}
  (void)length(buf);
}

// A local pointer passed on: the message offers declaring it a string.
void g(char *_Nullable __single p) {
  char buf[4] = "ab";
  char *q = buf;
  retain(q); // expected-error {{declare 'q' as a string ('const char *__null_terminated q') if it only ever holds strings, annotate 's' '_Noescape'}}
  (void)p;
}

// Inferred: a function whose body this file has already seen, and that only
// reads the parameter (or passes it to another such parameter), keeps it only
// for the call (issue #2).
int printf(const char *, ...);
void reads(const char *pc) {
  if (pc && pc[0] == 'a')
    return;
  printf("%s\n", pc);
}
static void passes(const char *pc) { reads(pc); }
const char *returns(const char *pc) { return pc; }
void keepc(const char *s);
void hands_on(const char *pc) { keepc(pc); }
void declared(const char *pc);
void arith(const char *pc) { printf("%s", pc + 1); }
void stores(const char *pc) { const char *q = pc; printf("%s", q); }
void later(const char *pc);
void variadic(const char *f, ...);
void to_variadic(const char *pc) { variadic("x", pc); }

void h(void) {
  char buf[4] = "ab";
  reads(buf);
  passes(buf);
  (void)returns(buf);   // expected-error {{'pc' may keep the pointer}} expected-error {{the result is a string inside a buffer}}
  hands_on(buf);        // expected-error {{'pc' may keep the pointer}}
  declared(buf);        // expected-error {{'pc' may keep the pointer}}
  arith(buf);           // expected-error {{'pc' may keep the pointer}}
  stores(buf);          // expected-error {{'pc' may keep the pointer}}
  later(buf);           // expected-error {{'pc' may keep the pointer}}
  to_variadic(buf);     // expected-error {{'pc' may keep the pointer}}
}
// Defined after the call above: that call did not see this body.
void later(const char *pc) { printf("%s", pc); }
