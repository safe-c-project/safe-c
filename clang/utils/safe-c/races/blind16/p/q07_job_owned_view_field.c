#include <stdlib.h>
#include "text.h"
struct job { struct str *_Owned _Nullable s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { long t = 0; struct str *_Nullable s = j->s; for (int n = 0; s && n < 100000; n++) if (s->len) t += s->p[0]; free(_Take(j->s)); free(j); return (int)(t & 1); }
int main(void) {
  char buf[8] = "abcdefg";
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  struct str *_Owned _Nullable s = calloc(1, sizeof *s);
  if (!s) { free(j); return 1; }
  *s = (struct str){ buf, 7 };
  j->s = s;
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 100000; n++) buf[0] = (char)n;
  return workers_join(&w);
}
