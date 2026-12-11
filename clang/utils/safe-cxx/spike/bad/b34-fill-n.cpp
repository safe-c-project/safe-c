// expect: 'fill_n' is not allowed in Safe C++; it is not on the Safe C++ library list
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
void f() {
  std::vector<int> v(2);
  std::fill_n(v.data(), 100, 0);
}
