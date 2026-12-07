// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <string>
#include <string_view>
#include <variant>
int main() {
  std::variant<int, std::any> var;
  {
    std::string t(64, 'a');
    var.emplace<1>(std::string_view(t));
  }
  return (int)std::any_cast<std::string_view>(std::get<1>(var))[3];
}
