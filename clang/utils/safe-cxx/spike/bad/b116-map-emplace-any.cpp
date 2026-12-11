// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <map>
#include <string>
#include <string_view>
int main() {
  std::map<int, std::any> m;
  {
    std::string t(64, 'a');
    m.emplace(1, std::string_view(t));
  }
  return (int)std::any_cast<std::string_view>(m[1])[3];
}
