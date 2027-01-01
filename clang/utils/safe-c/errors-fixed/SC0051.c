// why: Dividing by zero doesn't have a result in C. Test the divisor first.
int f(int x, int y) {
  return y != 0 ? x / y : 0;
}
