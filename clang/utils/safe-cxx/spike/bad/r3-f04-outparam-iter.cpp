// expect: a parameter that is a non-const reference to a reference, pointer, view or iterator
#include <vector>
void f(std::vector<int> &v, std::vector<int>::iterator &it) { it = v.begin(); }
int main() {
  std::vector<int> v(10), w(10);
  auto it = w.begin();
  f(v, it);
  v.resize(1000);
  return *it;
}
