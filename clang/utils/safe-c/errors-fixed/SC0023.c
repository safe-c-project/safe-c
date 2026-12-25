// why: `_Nullable` says that `p` may be null, and reading through null crashes or worse. Test it first.
int f(int *_Nullable p) {
  return p ? *p : 0;
}
