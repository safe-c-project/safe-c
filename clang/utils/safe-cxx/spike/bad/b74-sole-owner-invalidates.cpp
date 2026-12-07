// expect: 'r' points into 'a', which a later call may move or free before 'r' is used
// The sole owner may change its object, but borrows into it still end.
#include <memory>
#include <vector>
struct S {
  std::vector<int> v{1, 2, 3};
  void grow() { v.push_back(4); }
};
int main() {
  auto a = std::make_shared<S>();
  int& r = a->v[0];
  a->grow();
  return r;
}
