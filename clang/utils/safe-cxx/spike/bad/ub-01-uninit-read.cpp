// expect: variable 'x' is used uninitialized whenever 'if' condition is false
// A local read before any write: zeroed under -fsafe-cxx, garbage without it.
int pick(bool c) {
  int x;
  if (c)
    x = 1;
  return x;
}
int main() { return pick(false); }
