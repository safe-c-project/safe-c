#include <stdlib.h>
#include <stdio.h>
/* same order, reading a number not through a call */
int main(void) {
  static const int tbl[4][4] = {{1, 2, 3, 4}};
  int *_Owned _Nullable q = malloc(sizeof(int));
  if (!q) return 1;
  *q = 0;
  const int *e = &tbl[*q][(free(q), 1)];
  return *e - 2;
}
