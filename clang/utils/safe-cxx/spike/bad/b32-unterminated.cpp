// expect: raw pointer passed to unchecked library function 'basic_string<0>'; only a strin
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
size_t f() {
  std::vector<char> v{'a'};
  std::string s(v.data());
  return s.size();
}
