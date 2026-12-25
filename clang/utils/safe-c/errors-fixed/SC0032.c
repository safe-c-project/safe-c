// why: An array of 3 elements has indexes 0, 1 and 2. Index 3 is past the end.
int f(void) {
  int a[3] = {1, 2, 3};
  return a[2];
}
