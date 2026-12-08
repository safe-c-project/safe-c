// expect: 'a' points into 'l', which a later call may move or free before 'a' is used
// Two references from one guard: push_back through the second may move the
// element the first names.
#include <safe/guarded.hpp>
#include <vector>
int main() {
  safe::guarded<std::vector<int>> g(std::vector<int>{1});
  auto l = g.lock();
  int &a = l.get()[0];
  l.get().push_back(2);
  return a;
}
