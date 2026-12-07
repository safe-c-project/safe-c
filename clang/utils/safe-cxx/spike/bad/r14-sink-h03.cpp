// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <numeric>
#include <span>
#include <utility>
#include <vector>
int main() {
  std::vector<int> v{5};
  std::vector<int> w(100, 3);
  std::transform(w.begin(), w.end(), std::back_inserter(v),
                 [sp = std::span<const int>(v)](int x) { return sp[0] + x; });
  printf("%zu\n", v.size());
}
