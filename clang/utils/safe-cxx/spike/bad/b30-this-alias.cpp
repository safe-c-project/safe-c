// expect: an argument that overlaps a mutable reference argument
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
struct S {
  std::vector<int> v{1};
  void add(const int &x) {
    v.push_back(x);
    v.push_back(x);
  }
};
void f() {
  S s;
  s.add(s.v[0]);
}
