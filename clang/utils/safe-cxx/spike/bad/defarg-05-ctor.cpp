// expect: pointer arithmetic
// Default argument of a constructor.
static constexpr char kT[] = "abcd";
int idx() { return 9; }
struct S {
  int v = 0;
  S(int c = *(kT + idx())) : v(c) {}
};
int main() { S s; return s.v == 77; }
