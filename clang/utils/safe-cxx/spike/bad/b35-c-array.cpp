// expect: indexing a C array or raw pointer
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
int f(int i) {
  int a[2] = {1, 2};
  return a[i];
}
