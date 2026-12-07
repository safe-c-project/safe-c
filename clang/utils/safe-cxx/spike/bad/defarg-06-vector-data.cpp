// expect: indexing a C array or raw pointer
// Default argument indexes the raw pointer of a vector: heap overflow.
#include <vector>
int idx() { return 5; }
int f(int c = std::vector<int>(2).data()[idx()]) { return c; }
int main() { return f() == 77; }
