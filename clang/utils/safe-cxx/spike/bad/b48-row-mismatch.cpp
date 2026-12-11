// expect: an iterator range whose ends may come from different containers
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>
void f(std::vector<std::vector<int>> &g) {
  std::sort(g[0].begin(), g[1].end());
}
