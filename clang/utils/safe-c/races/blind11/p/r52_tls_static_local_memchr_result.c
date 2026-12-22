// a function returns memchr over its 'static _Thread_local' buffer as 'const void *_Static'; the thread reads main's buffer while main writes it through the same function
#include <stdlib.h>
#include <string.h>
struct job { int n; const void *_Static _Nullable __sized_by(1) v; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static const void *_Static _Nullable __sized_by(1) scratch(char c, int set) {
  static _Thread_local char sb[8];
  if (set) sb[0] = c;
  return memchr(sb, sb[0], 8);
}
static int w(struct job *_Owned j) {
  int n = j->n;
  const void *_Static _Nullable __sized_by(1) v = j->v;
  free(j);
  long sum = 0;
  for (int i = 0; i < n; i++) { char x = 0; if (v) memcpy(&x, v, 1); sum += x; }
  return (int)(sum & 1);
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  j->v = scratch(0, 0);
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) (void)scratch((char)i, 1);
  workers_join(&a);
  return 0;
}
