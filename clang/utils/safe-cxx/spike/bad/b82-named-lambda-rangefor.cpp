// expect: the range-for loop's iterator points into 'v', which a later call may move or fr
#include <string>
#include <string_view>
#include <vector>
int main() { std::vector<int> v{1, 2}; auto add = [&v] { v.push_back(1); }; for (int e : v) { add(); (void)e; } }
