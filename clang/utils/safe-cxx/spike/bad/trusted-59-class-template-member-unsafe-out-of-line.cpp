// expect: __unsafe on a later declaration only
// ... and of a member of a class template defined out of line.
#include <vector>
template <class T> class Box {
 public:
  int f(T x);
};
template <class T> __unsafe int Box<T>::f(T x) {
  std::vector<int> v(1, 5);
  int& r = v[0];
  v.resize(1000);
  return r + (int)x;
}
int main() {
  Box<int> b;
  return b.f(1);
}
