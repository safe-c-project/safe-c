// expect: '#pragma clang diagnostic' may not lower a diagnostic in Safe C++
#include <vector>
#pragma clang diagnostic ignored "-Wlifetime-safety-experimental-invalidation"
int f() {
  std::vector<int> v{1};
  int &x = v[0];
  v.push_back(2);
  return x;
}
