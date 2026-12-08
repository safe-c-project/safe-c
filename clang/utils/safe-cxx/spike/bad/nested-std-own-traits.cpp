// expect: error: std::char_traits or std::allocator of our own is not allowed in Safe C++
// A string with traits of our own, inside a vector: named as such, not as
// "std::traits of our own" (#174).
#include <string>
#include <vector>

struct MyTraits : std::char_traits<char> {};

int main() {
  std::vector<std::basic_string<char, MyTraits>> v;
  return static_cast<int>(v.size());
}
