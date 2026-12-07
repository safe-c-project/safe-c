// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <optional>
#include <string>
#include <string_view>
int main() {
  std::optional<std::any> o;
  {
    std::string t(64, 'a');
    o.emplace(std::string_view(t));
  }
  return (int)std::any_cast<std::string_view>(*o)[3];
}
