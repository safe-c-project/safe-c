// expect: 'memcpy'
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
void f(std::vector<char> &d, const std::string &s) {
  std::memcpy(d.data(), s.c_str(), 100);
}
