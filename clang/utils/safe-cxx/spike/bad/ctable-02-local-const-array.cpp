// expect: indexing a C array or raw pointer
// A const table on the stack: the bound check covers only static tables.
int get(int i) {
  const char t[4] = {'a', 'b', 'c', 0};
  return t[i];
}
int main(int argc, char**) { return get(argc + 5); }
