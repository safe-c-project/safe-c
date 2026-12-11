// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <string>
#include <string_view>
#include <tuple>
int main() {
  std::tuple<std::any> p;
  {
    std::string t(64, 'a');
    p = std::tuple<std::any>(std::string_view(t));
  }
  return (int)std::any_cast<std::string_view>(std::get<0>(p))[3];
}
