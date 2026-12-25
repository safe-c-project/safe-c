// why: `_Unchecked` says that the compiler doesn't track this pointer, so it may dangle. Read through it only in `__unsafe`, where you vouch that it is valid.
int f(int *_Unchecked p) {
  int v;
  __unsafe {
    v = *p;
  }
  return v;
}
