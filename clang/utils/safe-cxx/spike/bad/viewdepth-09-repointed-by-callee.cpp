// expect: which a later call may move or free
// A callee given a view by reference may re-point it deeper into what it
// already borrows.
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
void narrow(std::span<Node> &s) { s = std::span<Node>(s[0].children); }
int main() {
  std::vector<Node> roots(1);
  roots[0].children.resize(1);
  std::span<Node> a(roots);
  narrow(a);
  roots[0].children.reserve(1u << 20);
  std::printf("%d\n", a[0].value);
}
