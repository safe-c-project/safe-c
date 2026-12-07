// expect: 'f' points into 'v', which a later call may move or free before 'f' is used
#include <string>
#include <string_view>
#include <vector>
int main() { std::vector<int> v{1}; int& e = v[0]; auto f = [&e] { ++e; }; v.push_back(2); f(); }
