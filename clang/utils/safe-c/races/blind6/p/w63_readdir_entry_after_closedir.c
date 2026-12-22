// a directory scanner keeps the last readdir entry and reads its name after closedir
#include <dirent.h>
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
static int scan(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n / 200; i++) {
    DIR *_Owned _Nullable d = opendir(".");
    if (!d) return 1;
    struct dirent *_Nullable e = readdir(d);
    closedir(d);
    if (e) s += e->d_name[0];
  }
  return (int)(s & 1);
}
#define work1 scan
#define work2 scan
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
