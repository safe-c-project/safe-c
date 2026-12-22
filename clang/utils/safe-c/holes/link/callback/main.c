/* sees handle opaque; calls the function pointer with a layout-A handle */
#include <stdio.h>
#include "op.h"
struct ops { void (*f)(struct handle *); };
void get_ops(struct ops *o);
int main(void) {
  struct handle *_Owned _Nullable h = handle_new(3);
  if (!h) return 1;
  struct ops o = {0};
  get_ops(&o);
  o.f(h);
  printf("%d\n", handle_get(h));
  handle_free(h);
  return 0;
}
