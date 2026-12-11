// expect: local variable 't' does not live long enough
// A span of a view class: a view its method returns borrows what the element
// views.
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
struct [[gsl::Pointer]] W {
  std::string_view sv;
  W(std::string_view s) : sv(s) {}
  std::string_view get() const { return sv; }
};
std::string_view first(std::span<const W> s) { return s[0].get(); }
int main() {
  std::vector<W> ws;
  std::string_view r;
  {
    std::string t(100, 't');
    ws.push_back(W(t));
    r = first(ws);
  }
  return r[50];
}
