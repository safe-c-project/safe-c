#include <stdio.h>
struct s { int v[1000]; };
extern _Thread_local struct s tab[2];
int main(void) {
  tab[1].v[999] = 7;
  printf("%d\n", tab[1].v[999]);
  return 0;
}
