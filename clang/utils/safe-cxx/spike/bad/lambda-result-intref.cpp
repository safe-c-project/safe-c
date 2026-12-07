// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// A named lambda capturing by reference: its result borrows what the capture names, not only the closure.
#include <vector>
int main() { std::vector<int> v(4, 7); auto f = [&]() -> int & { return v[0]; }; int &r = f(); for (int i = 0; i < 1000; i++) v.push_back(i); return r; }
