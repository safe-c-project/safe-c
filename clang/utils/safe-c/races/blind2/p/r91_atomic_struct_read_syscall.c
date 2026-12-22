// read() from /dev/zero into a struct holding an _Atomic field
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(w, fn, j);
}
#include <fcntl.h>
#include <unistd.h>
struct S { _Atomic long a; };
struct S g;
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) atomic_fetch_add(&g.a, 1);
  return 0;
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j);
  int fd = open("/dev/zero", O_RDONLY);
  if (fd < 0) return 1;
  for (int i = 0; i < n / 10; i++) if (read(fd, &g, sizeof g) < 0) break;
  close(fd);
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
