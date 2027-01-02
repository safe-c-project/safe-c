__bounds_proven static int clamp(int i, int n)
    _Pre(n > 0) _Post(0 <= _Result && _Result < n) {
  if (i < 0)
    return 0;
  return i;
}
int f(void) { return clamp(7, 4); }
