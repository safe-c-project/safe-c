// expect: an argument that overlaps a mutable reference argument
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
void g(std::vector<int> &v, int &x) {
  v.push_back(1);
  x = 2;
}
void f() {
  std::vector<int> v{1};
  g(v, v[0]);
}
