// expect: 'r' points into 'X', which a later call may move or free before 'r' is used
#include <cstdio>
#include <string>
#include <vector>
template <class C, class V> void h_push(C &c, V v) { c.push_back(v); }
int main() {
  std::vector<std::string> X(4);
  auto &r = X.at(0);
  h_push(X, std::string("z"));
  std::printf("%zu\n", r.size());
}
