// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
// An iterator from a named lambda over a captured vector, used after the vector grows.
#include <vector>
int main() { std::vector<int> v(4, 7); auto f = [&v] { return v.begin(); }; auto it = f(); v.resize(1000); return *it; }
