// expect: an iterator range that is not X.begin(), X.end()
#include <list>
int main() {
  std::list<int> l{1, 2, 3};
  auto e = l.erase(l.end(), l.begin());
  (void)e;
  return l.size();
}
