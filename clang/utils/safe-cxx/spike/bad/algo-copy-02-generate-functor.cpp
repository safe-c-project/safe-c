// expect: the call's copy of the callable does not live long enough
// A named functor outlives the call, but generate lends the copy it made.
#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
struct Gen {
  std::string s = std::string(40, 'x');
  std::string_view operator()() const { return s; }
};
int main() {
  std::vector<std::string_view> v(1);
  Gen g;
  std::ranges::generate(v, g);
  return v[0][5] + (int)g.s.size();
}
