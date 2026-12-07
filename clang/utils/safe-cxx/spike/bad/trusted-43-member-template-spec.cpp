// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// An explicit specialization of an __unsafe member template is checked.
#include <vector>
class __unsafe C {
 public:
  template <class T> __unsafe int g(T x) const { return (int)x; }
};
template <> int C::g<double>(double) const { std::vector<int> v(1, 5); int& r = v[0]; v.resize(1000); return r; }
int main() { C c; return c.g(1.0); }
