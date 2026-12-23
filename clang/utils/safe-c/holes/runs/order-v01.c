#include <stdlib.h>
#include "safec.h"
/* ordinary shape: write through an advanced table pointer whose index consumes */
struct cur { const char *_Static __bidi_indexable p; };
static const char text[8] = "abcdefg";
struct item { int at; };
static int take(struct item *_Owned it) { int k = it->at; free(it); return k; }
int main(void) {
  struct cur c[2] = {0};
  c[1].p = text;
  struct item *_Owned _Nullable it = malloc(sizeof *it);
  if (!it) return 1;
  it->at = 1;
  c[take(it)].p += 2;
  return *c[1].p - 'c';
}
