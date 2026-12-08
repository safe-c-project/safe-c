// expect: '__builtin_clz' is not allowed in Safe C++
// r21: a builtin is declared where it is first called, so it was never checked against the library list;
// __builtin_clz(0) is undefined.
int f(unsigned x) { return __builtin_clz(x); }
int main() { return f(0) == 7; }
