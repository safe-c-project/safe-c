// expect: 'operator""s' is not allowed in Safe C++; it is not on the Safe C++ library list
#include <string>
using namespace std::literals;
int main() {
  std::string v = operator""s("ab", 64);
  return (int)v[40];
}
