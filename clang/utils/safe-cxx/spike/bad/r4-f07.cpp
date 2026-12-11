// expect: a destructor that can throw
#include <cstdio>
#include <stdexcept>
#include <string>
struct S {
  std::string s;
  ~S() noexcept(false) try { throw 1; } catch (...) {
    std::printf("%c\n", s[50]);
  }
};
int main() {
  try {
    S x;
    x.s.assign(100, 'a');
  } catch (...) {
  }
}
