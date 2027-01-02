// A thread that holds a lock takes another only after it in the declared order, whether it takes it itself or
// calls a function that does (safe-c-lean/SafeC/LockOrder.lean).
// REQUIRES: system-darwin
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only -Xclang -verify %t/order.c
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only -Xclang -verify %t/files.c
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only -Xclang -verify %t/circle.c
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only -Xclang -verify %t/thread.c
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only -Xclang -verify %t/later.c
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only -Xclang -verify %t/notlock.c

//--- locks.h
#include "mutex.h"
struct mutex a = MUTEX_INIT;
struct mutex b _Acquired_after(a) = MUTEX_INIT;
struct mutex c _Acquired_after(b) = MUTEX_INIT;
struct mutex other = MUTEX_INIT; // no order declared

//--- order.c
#include "locks.h"
static void takes_a(void) {
  mutex_lock(&a);
  mutex_unlock(&a);
}
static void deeper(void) { takes_a(); }
static void declared(void) {
  mutex_lock(&a);
  mutex_lock(&b);
  mutex_unlock(&b);
  mutex_unlock(&a);
}
static void through_b(void) {
  mutex_lock(&a);
  mutex_lock(&c);
  mutex_unlock(&c);
  mutex_unlock(&a);
}
static void one_at_a_time(void) {
  mutex_lock(&other);
  mutex_unlock(&other);
  mutex_lock(&a);
  mutex_unlock(&a);
}
static void undeclared(void) {
  mutex_lock(&a);
  mutex_lock(&other); // expected-error {{'other' is taken while 'a' is held, and no order is declared for the two, so two threads could wait for each other forever; declare 'other' '_Acquired_after(a)'}}
  mutex_unlock(&other);
  mutex_unlock(&a);
}
static void by_a_call(void) {
  mutex_lock(&b);
  takes_a(); // expected-error {{'takes_a' takes 'a' while 'b' is held, and 'a' is declared to come first; take 'a' before 'b'}}
  mutex_unlock(&b);
}
static void two_calls_deep(void) {
  mutex_lock(&b);
  deeper(); // expected-error {{'deeper' takes 'a' while 'b' is held}}
  mutex_unlock(&b);
}
static void held_already(void) {
  mutex_lock(&a);
  deeper(); // expected-error {{'deeper' takes 'a', which is already held here, so the call would wait forever}}
  mutex_unlock(&a);
}
static void required(void) _Requires(&a) {
  mutex_lock(&other); // expected-error {{'other' is taken while 'a' is held}}
  mutex_unlock(&other);
}
static void recurse(int n) {
  mutex_lock(&a);
  if (n)
    recurse(n - 1); // expected-error {{'recurse' takes 'a', which is already held here}}
  mutex_unlock(&a);
}
static void run(void (*f)(void)) { f(); }
static void kept(void) {
  run(takes_a); // expected-error {{'takes_a' takes 'a', and a call through a pointer doesn't say so}}
}
static void (*const table[])(void) = {deeper}; // expected-error {{'deeper' takes 'a', and a call through a pointer doesn't say so}}

//--- files.c
#include "locks.h"
void elsewhere(void);
void elsewhere_a(void) _Excludes(&a);
void unsaid(void) { // expected-error {{'unsaid' takes 'a', and its callers in other files have to know; declare it '_Excludes(&a)'}}
  mutex_lock(&a);
  mutex_unlock(&a);
}
void unsaid_call(void) { elsewhere_a(); } // expected-error {{'unsaid_call' takes 'a', and its callers in other files have to know}}
void said(void) _Excludes(&a);
void said(void) { elsewhere_a(); }
static void after(void) {
  mutex_lock(&b);
  elsewhere();
  elsewhere_a(); // expected-error {{'elsewhere_a' takes 'a' while 'b' is held}}
  mutex_unlock(&b);
}

//--- circle.c
#include "mutex.h"
extern struct mutex y;
struct mutex x _Acquired_after(y) = MUTEX_INIT; // expected-error {{'x' is declared to come before itself}}
struct mutex y _Acquired_after(x) = MUTEX_INIT; // expected-error {{'y' is declared to come before itself}}

//--- thread.c
#define THREAD_NAME workers
#define THREAD_JOB struct job
struct job { int n; };
#include "thread.h"
struct mutex a = MUTEX_INIT;
static int work(struct job *_Owned j) {
  mutex_lock(&a);
  mutex_unlock(&a);
  free(j);
  return 0;
}
static void start(struct workers *w, struct job *_Owned j) { workers_spawn(w, work, j); }
// 'spawn' calls 'work' itself when the system can't start a thread.
static void start_holding(struct workers *w, struct job *_Owned j) {
  mutex_lock(&a);
  workers_spawn(w, work, j); // expected-error {{'work' takes 'a', which is already held here}}
  mutex_unlock(&a);
}

//--- later.c
// A library function that keeps the function it is given calls it later, with any lock held.
#include "locks.h"
#include <stdlib.h>
static int n _Guarded_by(a) = 0;
static void takes_a(void) {
  mutex_lock(&a);
  n++;
  mutex_unlock(&a);
}
static void quiet(void) {}
static int by_value(const void *x, const void *y) {
  mutex_lock(&a);
  n++;
  mutex_unlock(&a);
  __unsafe { return *(const int *)x - *(const int *)y; }
}
void at_exit(void) {
  atexit(quiet);
  atexit(takes_a); // expected-error {{'takes_a' takes 'a', and 'atexit' may call it later, when that lock or another is held}}
}
// 'qsort' calls it before it returns: that is a call here, with what is held here.
void sorts(void) _Excludes(&a);
void sorts(void) {
  int v[3] = {3, 1, 2};
  qsort(v, 3, sizeof v[0], by_value);
}
void sorts_holding(void) _Excludes(&a);
void sorts_holding(void) {
  int v[3] = {3, 1, 2};
  mutex_lock(&a);
  qsort(v, 3, sizeof v[0], by_value); // expected-error {{'by_value' takes 'a', which is already held here}}
  mutex_unlock(&a);
}

//--- notlock.c
// An order is declared between locks only: on anything else Clang would drop it without a word.
#include "mutex.h"
int plain = 0;
int counter _Acquired_after(plain) = 0; // expected-error {{'counter' is not a lock, so it has no place in the order of locks}}
struct mutex real = MUTEX_INIT;
int late _Acquired_before(real) = 0; // expected-error {{'late' is not a lock, so it has no place in the order of locks}}
// expected-note@* {{2 errors above stopped the ownership check}}
