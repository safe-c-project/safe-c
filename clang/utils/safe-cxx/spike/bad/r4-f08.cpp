// expect: a function-try-block on a constructor or destructor
#include <cstdio>
#include <stdexcept>
#include <string>
struct S {
  std::string s;
  S(int) : s(100, 'a') {}
  S() try : S(1) { throw 1; } catch (...) {
    std::printf("%c\n", s[50]);
  }
};
int main() {
  try {
    S x;
  } catch (...) {
  }
}
