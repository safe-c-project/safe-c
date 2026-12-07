// expect: local variable 's' does not live long enough
#include <string>
#include <string_view>
int main() {
  std::string_view sv;
  for (int i = 0; i < 2; i++) {
    try {
      if (i == 1)
        return sv[0];
      std::string s = "a long string that lives on the heap ok";
      sv = s;
      throw 1;
    } catch (int) {
    }
  }
  return 0;
}
