// expect: temporary object does not live long enough
#include <optional>
#include <string>
#include <string_view>
std::optional<std::string_view> f(const std::string &s) {
  return std::string_view(s);
}
int main() {
  auto o = f(std::string(100, 'a'));
  return (*o)[50];
}
