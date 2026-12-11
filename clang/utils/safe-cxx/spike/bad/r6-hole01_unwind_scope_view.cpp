// expect: local variable 's' does not live long enough
#include <string>
#include <string_view>
int main() {
  std::string_view sv;
  try {
    std::string s = "a long string that lives on the heap ok";
    sv = s;
    throw 1;
  } catch (int) {
    return sv[0];
  }
  return 0;
}
