// expect: a field without a default value ('a')
#include <bit>
#include <string>
#include <string_view>
struct P {
  unsigned long a, b;
};
int main() {
  std::string s(100, 'a');
  P p = std::bit_cast<P>(std::string_view(s));
  p.b = 100000;
  std::string_view sv = std::bit_cast<std::string_view>(p);
  return sv[500];
}
