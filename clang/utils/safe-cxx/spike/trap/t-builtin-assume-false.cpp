// A false __builtin_assume traps, as Rust's assert! panics, instead of letting the
// optimizer delete the hardened bounds check on v[i].
#include <vector>
#include <cstdio>
int g(const std::vector<int> &v, unsigned i) { __builtin_assume(i < 4); return v[i]; }
int main(int argc, char **) { std::vector<int> v(4); std::printf("%d\n", g(v, 100000u * argc)); }
