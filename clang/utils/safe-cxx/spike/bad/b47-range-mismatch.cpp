// expect: an iterator range whose ends may come from different containers
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>
void f(std::vector<int> &v, std::vector<int> &w) {
  std::sort(v.begin(), w.end());
}
