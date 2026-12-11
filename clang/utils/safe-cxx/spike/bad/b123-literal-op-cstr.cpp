// expect: 'operator""s' is not allowed in Safe C++; it is not on the Safe C++ library list
#include <string>
using namespace std::literals;
int main() {
  std::string t(8, 'a');
  std::string v = operator""s(t.c_str(), 200);
  return (int)v[100];
}
