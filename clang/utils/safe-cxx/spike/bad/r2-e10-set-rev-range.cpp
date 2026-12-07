// expect: an iterator range that is not X.begin(), X.end()
#include <numeric>
#include <set>
int main() {
  std::set<int> s{1, 2};
  return std::accumulate(s.end(), s.begin(), 0);
}
