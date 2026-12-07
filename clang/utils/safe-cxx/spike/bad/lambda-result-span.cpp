// expect: 's' points into 'v', which a later call may move or free before 's' is used
// A span from a named lambda with an init-capture by reference.
#include <span>
#include <vector>
int main() { std::vector<int> v(4, 7); auto f = [&w = v] { return std::span<int>(w); }; std::span<int> s = f(); v.assign(1000, 1); return s[0]; }
