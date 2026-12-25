// expect: which a later call may move or free
// A reference to a child, from a span of the parents.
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
Node &kid(std::span<Node> s) { return s[0].children[0]; }
int main() {
  std::vector<Node> roots(1);
  roots[0].children.resize(1);
  Node &c = kid(std::span<Node>(roots));
  roots[0].children.reserve(1u << 20);
  std::printf("%d\n", c.value);
}
