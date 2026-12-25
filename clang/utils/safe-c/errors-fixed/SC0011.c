// why: `x` ends when the function returns, so its address is useless to the caller. Return the value instead.
int f(void) {
  int x = 1;
  return x;
}
