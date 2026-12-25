// why: When `c` is 0, `x` never gets a value, and reading it returns whatever was in memory. Give it a value on every path.
int f(int c) {
  int x = 0;
  if (c) x = 1;
  return x;
}
