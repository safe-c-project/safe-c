// expect: building a view from iterators or an initializer_list
#include <span>
#include <vector>
int main() {
  std::vector<int> v(10);
  std::span<int> s(v.begin(), 100);
  return s[50];
}
