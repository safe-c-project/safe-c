#include <ptrcheck.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
struct Parent { size_t n; struct Child { size_t big; const int *__counted_by(n) _Static _Nullable items; } child; };
static int peek(const struct Child *__single _Nonnull c, size_t i) {
  if (!c->items) return -1;
  return c->items[i];
}
static const int S[4] = {1, 2, 3, 4};
static const struct Child G = {.big = 4, .items = S};
int main(void) {
  struct Child c = G;
  c.big = 100000;
  printf("%d\n", peek(&c, 5));
}
