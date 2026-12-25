// why: When `x` is 0, the function ends without a value, and the caller reads garbage.
int f(int x) {
  if (x) return 1;
  return 0;
}
