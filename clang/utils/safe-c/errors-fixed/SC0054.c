// why: callers of `clamp` rely on its `_Post` without checking the result again, so every `return` has to prove it. `return i` without a test above it can return 7 when `n` is 4.
__bounds_proven static int clamp(int i, int n)
    _Pre(n > 0) _Post(0 <= _Result && _Result < n) {
  if (i < 0)
    return 0;
  if (i >= n)
    return n - 1;
  return i;
}
int f(void) { return clamp(7, 4); }
