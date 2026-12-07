// expect: pointer arithmetic
// Default argument does pointer arithmetic on a decayed table.
static constexpr char kT[] = "abcd";
int idx() { return 9; }
int f(int c = *(kT + idx())) { return c; }
int main() { return f() == 77; }
