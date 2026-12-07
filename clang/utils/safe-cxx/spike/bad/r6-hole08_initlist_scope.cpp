// expect: temporary object does not live long enough
#include <initializer_list>
#include <vector>
std::vector<int> g(std::initializer_list<int> il) { return il; }
int main() {
  std::initializer_list<int> a = {1, 2};
  std::vector<int> v;
  for (int i = 0; i < 2; i++) {
    std::initializer_list<int> b = {i, i, i};
    if (i == 0)
      a = b;
  }
  v = g(a);
  return v[0];
}
