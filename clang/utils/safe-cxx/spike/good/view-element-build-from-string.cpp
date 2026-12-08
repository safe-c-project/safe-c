// Building a std view element from a string the library takes by forwarding
// reference reads the string: it stays usable, and the views stay valid.
// Pins the buildsStdViewElement exemption, which the exemption audit kept.
#include <optional>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::string s = "abc";
  std::vector<std::string_view> v;
  v.emplace_back(s);
  std::optional<std::string_view> o(s);
  o.emplace(s);
  return (int)v[0].size() + (int)o->size() - 6;
}
