// expect: 'operator""s' is not allowed in Safe C++; it is not on the Safe C++ library list
#include <cstddef>
#include <string>
std::string operator""_big(const char *p, std::size_t n) {
  return std::literals::operator""s(p, n + 100);
}
int main() {
  std::string v = "ab"_big;
  return (int)v[50];
}
