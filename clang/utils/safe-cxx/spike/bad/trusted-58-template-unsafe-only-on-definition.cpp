// expect: __unsafe on a later declaration only
// __unsafe must appear on the first declaration of a function template too.
#include <vector>
template <class T> int f(T x);
template <class T> __unsafe int f(T x) {
  std::vector<int> v(1, 5);
  int& r = v[0];
  v.resize(1000);
  return r + (int)x;
}
int main() { return f(1); }
