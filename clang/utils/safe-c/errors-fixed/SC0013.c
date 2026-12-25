// why: Callers assume that a returned pointer comes from the first pointer parameter. If it comes from another one, they would track the wrong memory. Put the parameter you return first.
int *second(int *b, int *a) {
  *a = 1;
  return b;
}
