// expect: which a later call may move or free
// A span of ints inside an element of a span of vectors.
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
std::span<int> row(std::span<std::vector<int>> g) { return std::span<int>(g[0]); }
int main() {
  std::vector<std::vector<int>> g(1, std::vector<int>(1));
  std::span<int> r = row(std::span<std::vector<int>>(g));
  g[0].reserve(1u << 20);
  std::printf("%d\n", r[0]);
}
