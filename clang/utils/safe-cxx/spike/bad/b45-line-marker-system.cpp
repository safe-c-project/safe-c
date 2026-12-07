// expect: a line marker with the system-header flag is not allowed under -fsafe-c: Safe C 
#include <vector>
# 1 "fake_system.h" 1 3
int f() {
  std::vector<int> v{1};
  int &x = v[0];
  v.push_back(2);
  return x;
}
