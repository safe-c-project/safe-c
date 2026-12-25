// expect: 'assume' can switch off Safe C's checks; remove it, or keep it only in code annotated '__unsafe'
// [[assume]] would let the optimizer delete the hardened bounds check on v[i].
#include <vector>
#include <cstdio>
int g(const std::vector<int> &v, unsigned i) { [[assume(i < 4)]]; return v[i]; }
int main(int argc, char **) { std::vector<int> v(4); std::printf("%d\n", g(v, 100000u * argc)); }
