// expect: an iterator range that is not X.begin(), X.end()
#include <set>
int main() {
  std::set<int> s{1, 2};
  std::set<int> t;
  t.insert(s.end(), s.begin());
  return t.size();
}
