// expect: an argument that overlaps a mutable reference argument
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
void f() {
  std::vector<int> v{1, 2};
  for (int &x : v)
    v.push_back(x);
}
