/* Threads. Include it once for each kind of job a thread is given:
     #define THREAD_NAME workers
     #define THREAD_JOB struct job
     #include "thread.h"
   The job is a struct that owns everything it points to ('_Owned' or
   '_Static' pointers, no borrows), so the new thread shares no memory with
   this one. The function it runs takes the job and frees it:
     int work(struct job *_Owned j);
     struct workers w = {};
     workers_spawn(&w, work, j);          j moves into the new thread
     int r = workers_join(&w);           waits for it; work's result
   A spawned thread must be joined: the compiler says so if a handle in a
   variable is not, but not for handles in an array, so join each of those.
   Spawning twice into one handle without a join in between leaves the first
   thread unjoined: it runs on with the job it owns, which is a leak, not a
   race, but join each spawn. If no
   thread can be started, work runs right away on this one and join returns
   its result, so the job is never lost.

   Data the threads share lives in globals marked with the lock that guards it:
     struct mutex lock = MUTEX_INIT;
     int hits _Guarded_by(lock);
     mutex_lock(&lock); hits++; mutex_unlock(&lock);
   Reaching it without the lock is a compile error, and so is a global any
   thread could change that is not '_Thread_local', '_Atomic', guarded by a
   lock, or 'const'. */
#if !defined(THREAD_NAME) || !defined(THREAD_JOB)
#error "define THREAD_NAME and THREAD_JOB before including thread.h"
#endif
#include "safec.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "mutex.h"

/* A pthread_t local: an integer on glibc, a pointer on macOS and musl, where
   pthread_create wants it '__single' (a local pointer would be
   '__bidi_indexable'). */
#ifndef THREAD_PTHREAD_T_
#ifdef __GLIBC__
#define THREAD_PTHREAD_T_ pthread_t
#else
#define THREAD_PTHREAD_T_ pthread_t __single
#endif
#endif

#define THREAD_JOIN_(a, b) a##_##b
#define THREAD_JOIN(a, b) THREAD_JOIN_(a, b)
#define THREAD_(f) THREAD_JOIN(THREAD_NAME, f)

/* What the new thread is handed: the function, its job, and where it leaves
   the result. Freed by join, after the thread has ended. Both structs are
   '_Private': while the thread runs, the spawner must not reach what the
   thread uses through its handle. */
struct _Private THREAD_(run) {
  int (*fn)(THREAD_JOB *_Owned);
  THREAD_JOB *_Owned _Nullable job;
  int result;
};
struct _Private THREAD_NAME {
  struct THREAD_(run) *_Owned _Nullable run;
  /* The pthread_t, as bytes: a pointer on macOS and musl, an integer on glibc
     (issue 5). Set only while run is. */
  unsigned char id[sizeof(pthread_t)];
  int result; /* when the job ran on this thread */
};

__unsafe static inline void *_Nullable THREAD_(start)(void *_Nullable arg) {
  __unsafe {
    struct THREAD_(run) *r = (struct THREAD_(run) *)arg;
    r->result = r->fn(_Take(r->job));
  }
  return NULL;
}

/* Moves job into a new thread running fn(job). */
__unsafe static inline void THREAD_(spawn)(struct THREAD_NAME *t,
                                           int (*fn)(THREAD_JOB *_Owned),
                                           THREAD_JOB *_Owned _Send job) {
  t->run = NULL;
  struct THREAD_(run) *_Owned _Nullable r = calloc(1, sizeof *r);
  if (!r) {
    t->result = fn(job);
    return;
  }
  r->fn = fn;
  r->job = job;
  __unsafe {
    THREAD_PTHREAD_T_ id;
    if (pthread_create(&id, NULL, THREAD_(start), (void *)r) != 0) {
      t->result = fn(_Take(r->job));
      free(r);
      return;
    }
    memcpy(t->id, &id, sizeof id);
  }
  t->run = r;
}

/* Waits for the thread to end and returns what fn returned. */
__unsafe static inline int THREAD_(join)(struct THREAD_NAME *_Empties t) {
  struct THREAD_(run) *_Owned _Nullable r = _Take(t->run);
  if (!r)
    return t->result;
  __unsafe {
    THREAD_PTHREAD_T_ id;
    memcpy(&id, t->id, sizeof id);
    pthread_join(id, NULL);
  }
  int result = r->result;
  free(r);
  return result;
}

#undef THREAD_NAME
#undef THREAD_JOB
