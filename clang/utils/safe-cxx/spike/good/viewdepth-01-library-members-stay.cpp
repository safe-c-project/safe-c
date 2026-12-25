// run:
// A standard view's own members (first, subspan, substr) stay in the elements
// the view names, so a change inside an element keeps their results.
#include <cstdio>
#include <span>
#include <string>
#include <string_view>
#include <vector>
struct Node {
  std::vector<Node> children;
  std::string name = "n";
  int value = 42;
};
int main() {
  std::vector<Node> roots(2);
  std::span<Node> a(roots);
  std::span<Node> c = a.first(1);
  std::span<Node> d = a.subspan(1);
  c[0].children.reserve(64);
  std::string_view v = std::string_view(roots[1].name).substr(0, 1);
  std::printf("%d %d %c\n", c[0].value, d[0].value, v[0]);
}
