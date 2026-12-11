// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <string>
#include <string_view>
#include <unordered_map>
int main() {
  std::unordered_map<int, std::any> m;
  {
    std::string t(64, 'a');
    m.try_emplace(1, std::string_view(t));
  }
  return (int)std::any_cast<std::string_view>(m[1])[3];
}
