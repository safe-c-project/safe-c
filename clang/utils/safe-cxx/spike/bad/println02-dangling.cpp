// expect: temporary object does not live long enough
// A view of a temporary string, printed after the temporary is gone.
#include <print>
#include <string>
#include <string_view>

int main() {
  std::string_view v = std::string("abc") + "d";
  std::println("{}", v);
}
