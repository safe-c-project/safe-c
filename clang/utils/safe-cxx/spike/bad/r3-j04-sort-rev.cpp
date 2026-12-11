// expect: an iterator range that is not X.begin(), X.end()
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v(20, 1);
  std::sort(v.end(), v.begin());
  return v[0];
}
