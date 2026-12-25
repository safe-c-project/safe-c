// why: `_Static` promises that the text lives as long as the program. A parameter may point at a caller's buffer. Return a plain borrow, and the caller keeps track of it.
const char *name(const char *s) {
  return s;
}
