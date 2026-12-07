// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <numeric>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
int main() {
  std::vector<int> v{5};
  std::vector<int> w(100, 3);
  std::string s(40, 'a');
  std::string t(100, 'b');
  std::transform(w.begin(), w.end(), std::back_inserter(v),
                 [&e = v.front()](int x) { return e + x; });
  printf("%zu %zu\n", v.size(), s.size());
}
