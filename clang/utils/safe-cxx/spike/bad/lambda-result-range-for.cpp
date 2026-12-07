// expect: the range-for loop's iterator points into 'v', which a later call may move or fr
// Range-for over a named lambda result while the captured vector grows.
#include <vector>
int main() { std::vector<int> v(4, 7); auto f = [&]() -> std::vector<int> & { return v; }; int t = 0; for (int x : f()) { v.push_back(x); t += x; } return t; }
