// expect: raw pointer passed to unchecked library function 'strlen'; only a string literal
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
size_t f() {
  char c = 'a';
  return std::strlen(&c);
}
