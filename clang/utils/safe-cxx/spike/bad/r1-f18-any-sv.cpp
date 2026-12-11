// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <string>
#include <string_view>
int main() {
  std::any a;
  {
    std::string s(100, 'a');
    a = std::string_view(s);
  }
  return std::any_cast<std::string_view>(a)[50];
}
