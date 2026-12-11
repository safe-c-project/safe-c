// expect: passing a reference, view or iterator variable to be changed
#include <string>
#include <string_view>
#include <utility>
int main() {
  std::string_view sv = "lit";
  {
    std::string a(100, 'x');
    std::string_view t = a;
    std::swap(sv, t);
  }
  return sv[0];
}
