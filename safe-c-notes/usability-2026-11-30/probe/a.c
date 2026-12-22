#include <stdio.h>
int main(void) {
  const char *_Static parts[3] = {0};
  parts[0] = "a"; parts[1] = "b"; parts[2] = "c";
  const char *q[2] = {0};
  struct { const char *_Static name; int v; } t[] = {{"x", 1}, {"y", 2}};
  puts(parts[0]); puts(t[0].name);
  (void)q;
  return 0;
}
