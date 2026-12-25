// why: Dividing by zero has no result in C. Test the divisor first.
int f(int x, int y) {
  return y != 0 ? x / y : 0;
}
