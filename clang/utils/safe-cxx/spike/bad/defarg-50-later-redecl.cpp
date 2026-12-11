// expect: pointer arithmetic
// A default argument added on a later declaration of the function.
static constexpr char kT[] = "abcd";
int idx() { return 9; }
int h(int a, int b);
int h(int a, int b = *(kT + idx())) { return a + b; }
int main() { return h(1) == 77; }
