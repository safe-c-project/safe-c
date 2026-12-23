#include <stdio.h>
struct s { int v[4000]; };
extern const struct s tab[2];
int main(void) {
  long n = 0;
  for (int i = 0; i < 4000; i++)
    n += tab[1].v[i];
  printf("%ld\n", n);
  return 0;
}
