// A guarded global passed to a call needs its lock when the call runs, not
// only when the argument is evaluated.
// RUN: %clang -fsafe-c -I %S/../../../safe-c-std -fsyntax-only -Xclang -verify %s
#include <stdlib.h>
#include <string.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
struct pair { long a, b; long c[4]; };
long hits[4] _Guarded_by(lock);
struct pair g _Guarded_by(lock);
static void fill(long *__counted_by(n) p, int n) { for (int i = 0; i < n; i++) p[i] = i; }
static long sum(struct pair p, int k) { return p.a + p.b + k; }

void decayed(void) _Excludes(&lock) {
  mutex_lock(&lock);
  fill(hits, (mutex_unlock(&lock), 4)); // expected-error {{'hits' is guarded by}} expected-note 0+ {{}}
}
long by_value(void) _Excludes(&lock) {
  mutex_lock(&lock);
  return sum(g, (mutex_unlock(&lock), 0)); // expected-error {{'g' is guarded by}} expected-note 0+ {{}}
}
void member(void) _Excludes(&lock) {
  mutex_lock(&lock);
  fill(g.c, (mutex_unlock(&lock), 4)); // expected-error {{'g' is guarded by}} expected-note 0+ {{}}
}
void library(struct pair *to) _Excludes(&lock) {
  mutex_lock(&lock);
  memcpy(to, &g, (mutex_unlock(&lock), sizeof *to)); // expected-warning 0+ {{}} expected-error {{'g' is guarded by}} expected-note 0+ {{}}
}

// Accepted.
long held(struct pair *to) _Excludes(&lock) {
  mutex_lock(&lock);
  fill(hits, 4);
  fill(g.c, 4);
  memcpy(to, &g, sizeof *to);
  long r = sum(g, 0) + hits[1];
  mutex_unlock(&lock);
  return r;
}
