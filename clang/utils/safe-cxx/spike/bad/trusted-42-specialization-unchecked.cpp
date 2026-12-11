// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// An explicit specialization of an __unsafe template is its own function:
// it is checked unless it is marked __unsafe itself.
#include <vector>
template <class T> __unsafe int f(T x) { return (int)x; }
template <> int f<double>(double) { std::vector<int> v(1, 5); int& r = v[0]; v.resize(1000); return r; }
int main() { return f(1.0); }
