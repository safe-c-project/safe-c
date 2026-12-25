// why: The ownership check follows one pointer at a time, and can't tell what the inner pointer of an `int **` borrows from. Pass the inner pointer itself.
int f(int *p) {
  return *p;
}
