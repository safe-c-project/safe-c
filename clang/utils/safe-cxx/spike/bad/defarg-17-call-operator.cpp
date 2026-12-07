// expect: pointer arithmetic
// Default argument of an operator().
static constexpr char kT[] = "abcd";
int idx() { return 9; }
struct F { int operator()(int c = *(kT + idx())) const { return c; } };
int main() { F f; return f() == 77; }
