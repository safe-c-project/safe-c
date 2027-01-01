struct S { int n = 0; };
static int len(const S &s) { return s.n; }
static int go(const S &s) { [[clang::musttail]] return len(s); }
int main() { S s; return go(s); }
