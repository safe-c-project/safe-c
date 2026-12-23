#include <stdio.h>
#include <sys/select.h>
void mark(fd_set *s);
int main(void) {
  struct { fd_set s; int after[4]; } x = {0};
  mark(&x.s);
  printf("%d\n", x.after[3]);
  return 0;
}
