// expect: pointer arithmetic
// Default argument of a lambda's parameter.
static constexpr char kT[] = "abcd";
int idx() { return 9; }
int main() {
  auto l = [](int c = *(kT + idx())) { return c; };
  return l() == 77;
}
