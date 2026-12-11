// expect: 'memcpy' is not allowed in Safe C++; it is not on the Safe C++ library list
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
void f(std::vector<char> &d, const std::string &s) {
  std::memcpy(d.data(), s.c_str(), 100);
}
