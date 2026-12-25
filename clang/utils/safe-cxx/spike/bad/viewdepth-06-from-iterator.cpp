// expect: which a later call may move or free
// An iterator argument reaches as deep as a view does.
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
std::span<Node> kids(std::vector<Node>::iterator it) { return std::span<Node>(it->children); }
int main() {
  std::vector<Node> roots(1);
  roots[0].children.resize(1);
  std::span<Node> k = kids(roots.begin());
  roots[0].children.reserve(1u << 20);
  std::printf("%d\n", k[0].value);
}
