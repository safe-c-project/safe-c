// two workers decode multibyte text with mbtowc, whose shift state is one static object in libc
#include <wchar.h>
#include <locale.h>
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
static int decode(struct job *_Owned j) {
  int n = j->n; free(j);
  long count = 0;
  for (int i = 0; i < n; i++) {
    wchar_t wc;
    mbtowc(NULL, NULL, 0);
    if (mbtowc(&wc, "ab", 2) > 0) count++;
  }
  return (int)(count & 1);
}
#define work1 decode
#define work2 decode
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
