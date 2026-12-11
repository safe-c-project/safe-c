// expect: a result of reduce that holds a reference, view or iterator
// reduce, same as accumulate: the result views an element of the range.
#include <numeric>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string> v(3, std::string(40, 'x'));
  std::string_view r = std::reduce(v.begin(), v.end(), std::string_view(),
                                   [](std::string_view a, std::string_view b) {
                                     return a.size() > b.size() ? a : b;
                                   });
  v.assign(1, "y");
  v.shrink_to_fit();
  return r[0];
}
