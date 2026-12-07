// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <vector>
void f(std::vector<int> &v) { std::copy(v.begin(), v.end(), v.begin()); }
