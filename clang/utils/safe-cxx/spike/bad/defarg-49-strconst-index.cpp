// expect: indexing a C array or raw pointer
// Default argument indexes a C-string constant pointer.
const char* const k = "ab";
int idx() { return 9; }
int f(int c = k[idx()]) { return c; }
int main() { return f() == 77; }
