// why: The result says whether `save` worked. If you drop it, a failure goes unnoticed.
__attribute__((warn_unused_result)) int save(int x);
int f(void) {
  if (save(1) != 0) return 1;
  return 0;
}
