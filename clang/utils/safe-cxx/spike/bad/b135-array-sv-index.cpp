// expect: temporary object does not live long enough
// An element of a temporary std::array of views of temporaries.
#include <array>
#include <cstdio>
#include <string>
#include <string_view>
std::string mk() { return std::string(40, 'x'); }
int main() {
  std::string_view x = std::array<std::string_view, 1>{mk()}[0];
  std::printf("%c\n", x[5]);
  return 0;
}
