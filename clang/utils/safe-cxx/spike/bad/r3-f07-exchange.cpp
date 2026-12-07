// expect: passing a reference, view or iterator variable to be changed
#include <string>
#include <string_view>
#include <utility>
int main() {
  std::string_view sv = "lit";
  std::string a(100, 'x');
  std::string_view old = std::exchange(sv, std::string_view(a));
  a = "y";
  a.shrink_to_fit();
  return sv[0];
}
