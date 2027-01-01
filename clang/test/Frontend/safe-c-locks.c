// Safe C's own lock checker, in the ownership checker: guarded data is touched
// only with its lock held, a lock is taken and given back only as '&lock' of a
// global lock, every path into a point holds the same locks, and a function
// returns holding what its '_Requires' and '_Acquires' say. Clang's
// thread-safety analysis, which Safe C also turns on (and whose errors cannot
// be silenced), is turned off here with a test-only option, so these errors
// come from the ownership checker alone. ok.c is accepted with both.
// REQUIRES: system-darwin
// RUN: rm -rf %t && split-file %s %t
// The driver refuses the option with -fsafe-c (it weakens a check), so these
// runs take the driver's own -cc1 command and add it there.
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only %t/bad.c -### 2>&1 | grep '"-cc1"' | sed 's/$/ "-mllvm" "-safe-c-no-thread-safety-analysis" "-verify"/' > %t/bad.sh
// RUN: sh %t/bad.sh
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only %t/ok.c -### 2>&1 | grep '"-cc1"' | sed 's/$/ "-mllvm" "-safe-c-no-thread-safety-analysis" "-verify"/' > %t/ok.sh
// RUN: sh %t/ok.sh
// RUN: %clang -fsafe-c -iquote %S/../../../safe-c-std -fsyntax-only -Xclang -verify %t/ok.c
// (-verify on bad.c also shows the option works: Clang's errors would be
// unexpected there, and the ownership checker does not run after them.)

//--- locks.h
#define THREAD_NAME workers
#define THREAD_JOB struct job
struct job { int n; };
#include "thread.h"
struct mutex lock = MUTEX_INIT;
struct mutex other _Acquired_after(lock) = MUTEX_INIT;
long hits _Guarded_by(lock);
static void bump(void) _Requires(&lock) { hits++; }
static void set(long *p) { *p = 1; }

//--- bad.c
#include "locks.h"
long no_lock(void) {
  return hits; // expected-error {{'hits' is guarded by 'lock', which is not held here; call 'mutex_lock(&lock)' first}}
}
void address_no_lock(void) {
  set(&hits); // expected-error {{'hits' is guarded by 'lock', which is not held here}}
}
void other_lock(void) _Excludes(&other) {
  mutex_lock(&other);
  hits = 1; // expected-error {{'hits' is guarded by 'lock', which is not held here}}
  mutex_unlock(&other);
}
void one_branch(int c) _Excludes(&lock) {
  if (c)
    mutex_lock(&lock); // expected-error {{'lock' is held on some paths into here and not on others; lock and unlock it on every path}}
  if (c)
    mutex_unlock(&lock);
}
void twice(void) _Excludes(&lock) {
  mutex_lock(&lock);
  mutex_lock(&lock); // expected-error {{'lock' is already held here, so taking it again would wait forever; give it back first}}
  mutex_unlock(&lock);
}
void unlock_not_held(void) {
  mutex_unlock(&lock); // expected-error {{'mutex_unlock' gives back 'lock', which is not held here}}
}
void return_holding(void) _Excludes(&lock) {
  mutex_lock(&lock);
  hits++;
} // expected-error {{'lock' is still held when 'return_holding' returns; call 'mutex_unlock(&lock)' first on every path, or annotate 'return_holding' '_Acquires(&lock)'}}
void return_early(int c) _Excludes(&lock) {
  mutex_lock(&lock);
  if (c)
    return; // expected-error {{'lock' is still held when 'return_early' returns}}
  mutex_unlock(&lock);
}
void requires_without(void) {
  bump(); // expected-error {{'bump' is called only with 'lock' held, and it is not held here; call 'mutex_lock(&lock)' first}}
}
void lock_parameter(struct mutex *m) {
  mutex_lock(m); // expected-error {{a lock is taken or given back only as '&lock' of a global lock}}
  mutex_unlock(m);
}
void unlock_in_loop(int n) _Excludes(&lock) {
  mutex_lock(&lock);
  for (int i = 0; i < n; i++) { // expected-error {{'lock' is held on some paths into here and not on others}}
    hits++;
    mutex_unlock(&lock);
  }
}
void says_acquires(void) _Acquires(&lock) {
} // expected-error {{'lock' is not held when 'says_acquires' returns, and 'says_acquires' says it is}}
void says_releases(void) _Releases(&lock) {
  hits++;
} // expected-error {{'lock' is still held when 'says_releases' returns}}
// Guarded only by a later declaration: Clang's analysis, run at the end of
// each function, does not see it yet (and accepts this, with or without the
// option), but the guard holds for every use.
extern long later;
long before_guard(void) {
  return later; // expected-error {{'later' is guarded by 'lock', which is not held here}}
}
long later _Guarded_by(lock);
long static_local(void) {
  static long calls _Guarded_by(lock) = 0;
  return calls++; // expected-error {{'calls' is guarded by 'lock', which is not held here}}
}

//--- ok.c
// expected-no-diagnostics
#include "locks.h"
long count(void) _Excludes(&lock) {
  mutex_lock(&lock);
  hits++;
  set(&hits);
  bump();
  long h = hits;
  mutex_unlock(&lock);
  return h;
}
void take(void) _Acquires(&lock) { mutex_lock(&lock); }
void give(void) _Releases(&lock) {
  hits = 0;
  mutex_unlock(&lock);
}
void under(void) _Requires(&lock) {
  bump();
  hits--;
}
long both(int n) _Excludes(&lock, &other) {
  long h = 0;
  for (int i = 0; i < n; i++) {
    take();
    under();
    if (hits > 3) {
      h = hits;
      give();
      continue;
    }
    mutex_unlock(&lock);
  }
  mutex_lock(&lock);
  mutex_lock(&other);
  mutex_unlock(&lock);
  mutex_unlock(&other);
  return h;
}
// A guarded static local's address is taken where it is declared, before the
// lock: it is checked where it is used.
long counted(void) _Excludes(&lock) {
  static long calls _Guarded_by(lock) = 0;
  mutex_lock(&lock);
  long r = ++calls;
  mutex_unlock(&lock);
  return r;
}
