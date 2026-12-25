// why: `limit` may be in memory that can't be written, and the optimizer assumes that it never changes. If it has to change, don't make it `const`.
void f(void) {
  int limit = 3;
  limit = 4;
  (void)limit;
}
