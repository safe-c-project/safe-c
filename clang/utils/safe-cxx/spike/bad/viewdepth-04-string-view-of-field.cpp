// expect: which a later call may move or free
// A string_view of an element's string, from a span of the elements.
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
std::string_view name(std::span<const Node> s) { return s[0].name; }
int main() {
  std::vector<Node> roots(1);
  std::string_view v = name(roots);
  roots[0].name = std::string(300, 'y');
  std::printf("%c\n", v[0]);
}
