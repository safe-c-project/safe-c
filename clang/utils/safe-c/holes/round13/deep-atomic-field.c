// expect: SC0028
#include <stdio.h>
#include <stdatomic.h>
#include <stdlib.h>
#define THREAD_NAME workers
#define THREAD_JOB struct job
struct job { int n; };
#include "thread.h"
struct s0 { _Atomic int n; };
struct s1 { struct s0 a; }; struct s2 { struct s1 a; }; struct s3 { struct s2 a; }; struct s4 { struct s3 a; };
struct s5 { struct s4 a; }; struct s6 { struct s5 a; }; struct s7 { struct s6 a; }; struct s8 { struct s7 a; };
struct s9 { struct s8 a; }; struct s10 { struct s9 a; };
struct s10 shared;
static int work(struct job *_Owned j) {
  int n = j->n;
  for (int i = 0; i < n; i++) atomic_fetch_add(&shared.a.a.a.a.a.a.a.a.a.a.n, 1);
  free(j);
  return 0;
}
static int peek(void) { struct s10 c = shared; return atomic_load(&c.a.a.a.a.a.a.a.a.a.a.n); }
int main(void) {
  struct job *j = malloc(sizeof *j);
  if (!j) return 1;
  *j = (struct job){100000};
  struct workers w;
  workers_spawn(&w, work, j);
  int s = 0;
  for (int i = 0; i < 1000; i++) s |= peek();
  workers_join(&w);
  printf("%d\n", s != 0);
  return 0;
}
