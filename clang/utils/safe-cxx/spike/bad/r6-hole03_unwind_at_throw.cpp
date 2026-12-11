// expect: local variable 's' does not live long enough
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::string_view sv;
  std::vector<int> e;
  try {
    std::string s = "a long string that lives on the heap ok";
    sv = s;
    return e.at(3);
  } catch (const std::exception &) {
    return sv[0];
  }
  return 0;
}
