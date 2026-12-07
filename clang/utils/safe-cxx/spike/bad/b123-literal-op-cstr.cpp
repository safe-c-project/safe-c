// expect: 'operator""s'
#include <string>
using namespace std::literals;
int main() {
  std::string t(8, 'a');
  std::string v = operator""s(t.c_str(), 200);
  return (int)v[100];
}
