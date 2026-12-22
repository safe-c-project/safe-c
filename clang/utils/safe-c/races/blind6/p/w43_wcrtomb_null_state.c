// wcrtomb and mbsrtowcs with NULL state in two encoder threads
#include <wchar.h>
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
static int enc(struct job *_Owned j) {
  int n = j->n; free(j);
  long c = 0;
  for (int i = 0; i < n; i++) {
    char out[8];
    c += (long)wcrtomb(out, L'a', NULL);
    wchar_t dst[4];
    const char *src = "hi";
    c += (long)mbsrtowcs(dst, &src, 4, NULL);
  }
  return (int)(c & 1);
}
#define work1 enc
#define work2 enc
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
