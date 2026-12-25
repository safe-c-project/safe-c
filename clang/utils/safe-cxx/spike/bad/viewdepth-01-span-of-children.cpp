// expect: which a later call may move or free
// A function given a view may return memory an element owns; a change to that
// element then frees it.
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
std::span<Node> kids(std::span<Node> s) { return std::span<Node>(s[0].children); }
int main() {
  std::vector<Node> roots(1);
  roots[0].children.resize(1);
  std::span<Node> k = kids(std::span<Node>(roots));
  roots[0].children.reserve(1u << 20);
  std::printf("%d\n", k[0].value);
}
