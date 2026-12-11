// expect: non-void function does not return a value in all control paths
// Falling off a non-void function: the caller gets whatever the optimizer left.
int sign(int x) {
  if (x > 0)
    return 1;
  if (x < 0)
    return -1;
}
int main() { return sign(0); }
