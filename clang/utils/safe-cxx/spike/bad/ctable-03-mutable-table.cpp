// expect: a mutable global or static variable
// A table that is not const is written through the index, past its end.
static char t[4] = "abc";
int main(int argc, char**) {
  t[argc + 3] = 'x';
  return t[0];
}
