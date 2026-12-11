// expect: local variable 't' does not live long enough
#include <string>
#include <string_view>
int main() {
  std::string k(100, 'k');
  std::string_view a = k;
  { std::string t(100, 't'); a.operator=(t); }
  return a[0];  // reads freed t
}
