// expect: a function-try-block on a constructor or destructor
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
int thrower() { throw std::runtime_error("x"); }
struct S {
  std::string s;
  std::vector<int> v;
  S() try : s(100, 'a'), v(thrower()) {
  } catch (...) {
    std::printf("%zu %c\n", s.size(), s[50]);
  }
};
int main() {
  try {
    S x;
  } catch (...) {
  }
}
