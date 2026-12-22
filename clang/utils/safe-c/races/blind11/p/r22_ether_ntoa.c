// ether_ntoa returns one static buffer; two threads write its first byte through a char * helper
#include <stdlib.h>
#include <string.h>
#include <net/ethernet.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void start(struct workers *t, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  workers_spawn(t, fn, j);
}
static void put(char *__null_terminated _Nullable p, char c) { if (p) *p = c; }
static void put1(char *_Nullable p, char c) { if (p) *p = c; }
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    char c = (i & 1) ? 'a' : 'b';
    struct ether_addr ea = {{1, 2, 3, 4, 5, 6}};
    put1(ether_ntoa(&ea), c);
  }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, w);
  start(&b, w);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
