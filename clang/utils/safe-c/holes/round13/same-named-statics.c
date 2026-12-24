// expect: SC0014
/* two static locals of one name: the checker finds neither's declaration, so
   the address of a '_Thread_local' one passes as '_Static' */
#include <stdlib.h>
struct job { const int *_Static ip; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
int work(struct job *_Owned j) {
  int r = 0;
  if (j->ip) for (int i = 0; i < 1000; i++) r += *j->ip;
  free(j);
  return r & 1;
}
int main(void) {
  struct workers a;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  { static _Thread_local int x; x++; }
  {
    static _Thread_local int x;
    j->ip = &x;
    workers_spawn(&a, work, j);
    for (int i = 0; i < 1000; i++) x++;
  }
  return workers_join(&a);
}
