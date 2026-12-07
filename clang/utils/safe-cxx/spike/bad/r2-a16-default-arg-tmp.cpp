// expect: a default argument that makes a temporary for a borrow
#include <string>
#include <string_view>
std::string_view id(std::string_view s = std::string(40, 'x')) { return s; }
int main() {
  std::string_view sv = id();
  return sv[30];
}
