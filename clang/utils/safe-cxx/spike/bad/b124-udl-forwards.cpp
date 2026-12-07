// expect: 'operator""s'
#include <cstddef>
#include <string>
std::string operator""_big(const char *p, std::size_t n) {
  return std::literals::operator""s(p, n + 100);
}
int main() {
  std::string v = "ab"_big;
  return (int)v[50];
}
