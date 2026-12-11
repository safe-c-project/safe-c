// expect: an iterator range that is not X.begin(), X.end()
#include <algorithm>
#include <vector>
std::vector<int>::const_iterator begin(const std::vector<int> &v) { return v.end(); }
std::vector<int>::const_iterator end(const std::vector<int> &v) { return v.begin(); }
int main() {
  const std::vector<int> v(4, 1);
  return (int)std::count_if(begin(v), end(v), [](int x) { return x == 9; });
}
