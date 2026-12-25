// why: `memset` would set `n` to 0 without the compiler noticing, and `n` is what says how long `data` is. Clear the elements and leave the count alone.
#include <string.h>
struct msg {
  int n;
  int data[__counted_by(n)];
};
void f(struct msg *m) {
  memset(m->data, 0, m->n * sizeof(int));
}
