// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Generic and mutable named lambdas too.
#include <vector>
int main() { std::vector<int> v(4, 7); auto f = [&](auto i) mutable -> int & { return v[i]; }; int &r = f(1); v.clear(); v.shrink_to_fit(); return r; }
