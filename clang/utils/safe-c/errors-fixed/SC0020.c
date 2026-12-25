// why: A range initializer runs `malloc` once and copies the result into every element, so two elements would own one block. Allocate each one.
#include <stdlib.h>
void f(void) {
  int *_Owned _Nullable a = malloc(sizeof(int));
  int *_Owned _Nullable b = malloc(sizeof(int));
  free(a);
  free(b);
}
