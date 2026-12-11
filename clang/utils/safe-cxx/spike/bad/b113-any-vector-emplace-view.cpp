// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::any> v;
  {
    std::string t(64, 'a');
    v.emplace_back(std::string_view(t));
  }
  return (int)std::any_cast<std::string_view>(v[0])[3];
}
