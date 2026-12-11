// safec-migrate gate fixture: what gets annotated, and what is left alone.
#include <stddef.h>

// Loop bound by a parameter: gets __counted_by(n).
int sum(const int *p, size_t n) {
  int s = 0;
  for (size_t i = 0; i < n; i++)
    s += p[i];
  return s;
}

// Guarded by an early return: gets __counted_by(len).
int at(const unsigned char *buf, size_t len, size_t i) {
  if (i >= len)
    return -1;
  return buf[i];
}

// Passes its parameter on to a counted one: gets the same count.
int sum_twice(const int *q, size_t m) { return sum(q, m) * 2; }

// Constant index: gets __counted_by(4) only if every caller can meet it.
int fourth(const int *v) { return v[3]; }
int call_fourth(void) {
  int a[4] = {1, 2, 3, 4};
  return fourth(a);
}

// Stored in a function pointer: left alone (annotating changes its type).
static int first(const int *p, size_t n) { return n ? p[0] : 0; }
int (*pick)(const int *, size_t) = first;

// Offset and kept: left alone.
const int *skip(const int *p, size_t n) { return n ? p + 1 : p; }

// A field whose sibling bounds every index: gets __counted_by(len).
struct buf {
  unsigned char *data;
  size_t len;
};
int total(const struct buf *b) {
  int s = 0;
  for (size_t i = 0; i < b->len; i++)
    s += b->data[i];
  return s;
}
