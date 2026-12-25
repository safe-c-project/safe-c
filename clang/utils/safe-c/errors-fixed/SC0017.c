// why: With `restrict`, the optimizer assumes that `a` and `b` never overlap, and nothing checks that they don't. Leave it out.
void f(int *a, int *b) {
  *a = *b;
}
