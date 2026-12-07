// expect: 'operator""s'
#include <string>
using namespace std::literals;
int main() {
  std::string v = operator""s("ab", 64);
  return (int)v[40];
}
