/* uniq -c over a fixed array of lines. */
#include <stdio.h>
#include <string.h>

#define NLINES 8
struct lines { const char *_Static v[NLINES]; };
static const struct lines lines = {{
    "apple", "apple", "banana", "banana", "banana", "cherry", "apple", "apple",
}};

struct run { const char *_Static line; int count; };

static int uniq(const struct lines *in, int n, struct run *__counted_by(max) out, int max) {
  int nout = 0;
  for (int i = 0; i < n; i++) {
    if (nout > 0 && strcmp(out[nout - 1].line, in->v[i]) == 0) {
      out[nout - 1].count++;
    } else if (nout < max) {
      out[nout].line = in->v[i];
      out[nout].count = 1;
      nout++;
    }
  }
  return nout;
}

int main(void) {
  struct run runs[NLINES] = {0};
  int n = uniq(&lines, NLINES, runs, NLINES);
  for (int i = 0; i < n; i++)
    printf("%4d %s\n", runs[i].count, runs[i].line);
  return n == 4 && runs[1].count == 3 ? 0 : 1;
}
