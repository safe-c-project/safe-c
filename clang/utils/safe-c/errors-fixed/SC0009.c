// why: `_Take` moves an owning pointer out of a variable or a field and leaves null there. An `int` doesn't own anything, so there is nothing to move.
int f(int n) {
  return n;
}
