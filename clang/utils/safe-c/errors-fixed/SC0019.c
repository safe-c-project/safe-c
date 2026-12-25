// why: The array starts with whatever was on the stack, so its pointers point anywhere until they are set. `= {0}` starts them all as null.
struct s {
  int *_Owned _Nullable p;
};
int f(void) {
  struct s a[4] = {0};
  return a[0].p ? 1 : 0;
}
