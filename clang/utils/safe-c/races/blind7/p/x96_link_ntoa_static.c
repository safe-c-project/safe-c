// link_ntoa static buffer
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
#include <sys/socket.h>
#include <net/if_dl.h>
static int w1(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 8; i++) { struct sockaddr_dl sd; memset(&sd, 0, sizeof sd); sd.sdl_len = sizeof sd; const char *_Nullable s = link_ntoa(&sd); if (s) acc += s[0] + id; }
  return (int)(acc & 1);
}
static int w2(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 8; i++) { struct sockaddr_dl sd; memset(&sd, 0, sizeof sd); sd.sdl_len = sizeof sd; const char *_Nullable s = link_ntoa(&sd); if (s) acc += s[0] + id; }
  return (int)(acc & 1);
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
