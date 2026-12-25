// run:
// A parser-style helper that moves the caller's view forward.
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
void advance(std::string_view &v) { v = v.substr(1); }
int main() {
  std::string s = "hello";
  std::string_view v(s);
  advance(v);
  std::printf("%c %zu\n", v[0], s.size());
}
