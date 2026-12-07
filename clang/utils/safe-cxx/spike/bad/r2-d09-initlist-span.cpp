// expect: building a view from iterators or an initializer_list
#include <initializer_list>
#include <span>
std::span<const int> f(std::initializer_list<int> il) { return il; }
int main() {
  std::span<const int> s = f({1, 2, 3});
  return s[0];
}
