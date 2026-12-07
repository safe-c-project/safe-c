// expect: 'f' points into 'v', which a later call may move or free before 'f' is used
#include <string>
#include <string_view>
#include <vector>
int main() { std::vector<int> v{1}; auto it = v.begin(); auto f = [it] { return *it; }; v.push_back(1); return f(); }
