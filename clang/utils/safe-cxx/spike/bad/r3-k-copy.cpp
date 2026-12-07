// expect: an iterator range that is not X.begin(), X.end()
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v(20, 1), w(100, 0);
  for (int i = 0; i < 20; i++)
    v[i] = 20 - i;
  std::copy(v.end(), v.begin(), w.begin());
  return v[0];
}
