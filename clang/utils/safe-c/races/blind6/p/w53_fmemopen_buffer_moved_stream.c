// a report is formatted into a stack buffer through fmemopen; the stream moves to a worker, which writes it while main still reads the buffer
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; int id; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned), int id) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->id = id;
  workers_spawn(w, fn, j);
}
struct sjob { FILE *_Owned _Nullable f; int n; };
#undef THREAD_NAME
#define THREAD_NAME writers
#define THREAD_JOB struct sjob
#include "thread.h"
static int writer(struct sjob *_Owned j) {
  int n = j->n;
  FILE *_Owned _Nullable f = _Take(j->f);
  free(j);
  if (!f) return 1;
  for (int i = 0; i < n; i++) { fputs("abcdefgh", f); if ((i & 7) == 0) { fflush(f); rewind(f); } }
  fclose(f);
  return 0;
}
static int work1(struct job *_Owned j) { free(j); return 0; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  char buf[256];
  memset(buf, 0, sizeof buf);
  FILE *_Owned _Nullable f = fmemopen(buf, sizeof buf, "w");
  if (!f) return 1;
  struct sjob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { fclose(f); return 1; }
  j->f = f;
  j->n = N;
  struct writers w = {};
  writers_spawn(&w, writer, j);
  long s = 0;
  for (int i = 0; i < N; i++) { s += buf[i & 255]; buf[(i * 3) & 255] = 0; }
  writers_join(&w);
  return (int)(s & 1);
}
