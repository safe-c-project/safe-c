// expect: 'fill_n'
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
void f() {
  std::vector<int> v(2);
  std::fill_n(v.data(), 100, 0);
}
