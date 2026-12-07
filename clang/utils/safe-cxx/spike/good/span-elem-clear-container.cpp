// An element read through a span borrows what the element views, not the
// vector: clearing the vector leaves it valid while the string lives.
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string_view first(std::span<const std::string_view> s) { return s[0]; }
int main() {
  std::string t(100, 't');
  std::vector<std::string_view> vs;
  vs.push_back(t);
  std::string_view r = first(vs);
  vs.clear();
  return r[50];
}
