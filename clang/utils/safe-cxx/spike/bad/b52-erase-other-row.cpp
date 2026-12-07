// expect: an iterator that may not come from this container
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>
void f(std::vector<std::vector<int>> &g) {
  auto it = g[1].begin();
  g[0].erase(it);
}
