// expect: an argument that overlaps a mutable reference argument
#include <string>
#include <string_view>
#include <vector>
int main() { std::vector<int> v{1}; auto add = [&v](int& x) { v.push_back(1); ++x; }; add(v[0]); }
