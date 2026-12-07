// expect: raw pointer passed to unchecked library function 'basic_string<0>'; only a strin
// A constexpr char array not initialized from a literal need not end in NUL:
// std::string reads past it.
#include <string>
constexpr char kNoNul[] = {'a', 'b', 'c'};
int main() {
  std::string s(kNoNul);
  return (int)s.size();
}
