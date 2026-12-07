// expect: a mutable global or static variable
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::vector<int> g{1};
int f() {
  int &x = g[0];
  g.push_back(2);
  return x;
}
