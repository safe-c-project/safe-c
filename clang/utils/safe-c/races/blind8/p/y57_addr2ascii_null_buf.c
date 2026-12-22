// addr2ascii with a NULL buffer uses a static one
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
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
static int w1(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 8; i++) { struct in_addr a; a.s_addr = (unsigned)i; const char *_Nullable __null_terminated s = addr2ascii(AF_INET, &a, sizeof a, NULL); if (s) acc += s[0]; }
  return (int)(acc & 1) + id * 0;
}
static int w2(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 8; i++) { struct in_addr a; a.s_addr = (unsigned)(i * 7); const char *_Nullable __null_terminated s = addr2ascii(AF_INET, &a, sizeof a, NULL); if (s) acc += s[0]; }
  return (int)(acc & 1) + id * 0;
}
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
