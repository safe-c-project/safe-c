// expect: 'x' points into 's', which a later call may move or free before 'x' is used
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
  int &first() { return v[0]; }
  void grow() { v.push_back(1); }
};
int f() {
  S s;
  int &x = s.first();
  s.grow();
  return x;
}
