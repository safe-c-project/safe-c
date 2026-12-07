// expect: local variable 'e' does not live long enough
#include <string>
int main() {
  std::string_view sv;
  try {
    throw std::string(100, 'x');
  } catch (const std::string &e) {
    sv = e;
  }
  return sv[0];
}
