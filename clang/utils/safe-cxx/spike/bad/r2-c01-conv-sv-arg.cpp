// expect: a conversion operator to a reference, pointer or view
#include <string>
#include <string_view>
struct N {
  std::string s = std::string(40, 'x');
  operator std::string_view() const { return s; }
};
std::string_view keep(std::string_view s) { return s; }
int main() {
  N n;
  std::string_view sv = keep(n);
  n.s = std::string(80, 'y');
  return sv[30];
}
