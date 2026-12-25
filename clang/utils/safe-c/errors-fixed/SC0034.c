// why: Nothing checks that the caller's array really has `n` elements. `__counted_by(n)` makes the compiler check it at every call.
int f(int n, int *__counted_by(n) a) {
  return n > 0 ? a[0] : 0;
}
