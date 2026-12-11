// expect: a result of accumulate that holds a reference, view or iterator
// accumulate hands back the last value the operation returned: a view of an
// element, which clear() frees.
#include <numeric>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string> v(3, std::string(40, 'x'));
  std::string_view r =
      std::accumulate(v.begin(), v.end(), std::string_view(),
                      [](std::string_view, std::string_view b) { return b; });
  v.clear();
  v.shrink_to_fit();
  return r[0];
}
