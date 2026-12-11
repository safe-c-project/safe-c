// expect: local variable 'buf' does not live long enough
// An optional view outlives the array it views.
#include <optional>
#include <string_view>
int main() {
  std::optional<std::string_view> o;
  {
    const char buf[] = "hello";
    o = std::string_view(buf);
  }
  return (*o)[0];
}
