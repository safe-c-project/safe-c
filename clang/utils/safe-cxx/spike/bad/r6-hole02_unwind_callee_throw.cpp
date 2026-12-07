// expect: local variable 's' does not live long enough
#include <string>
#include <string_view>
void boom() { throw 1; }
int main() {
  std::string_view sv;
  try {
    std::string s = "a long string that lives on the heap ok";
    sv = s;
    boom();
  } catch (...) {
    return sv[0];
  }
  return 0;
}
