// expect: indexing a C array or raw pointer
// Default argument of a function template, past a 2-D table.
static constexpr int kG[2][2] = {{1, 2}, {3, 4}};
int idx() { return 4; }
template <class T> T f(T c = kG[1][idx()]) { return c; }
int main() { return f<int>() == 77; }
