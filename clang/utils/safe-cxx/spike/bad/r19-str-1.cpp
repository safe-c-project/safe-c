// expect: resize_and_overwrite
#include <string>
#include <cstdio>
int main() {
  std::string s;
  s.resize_and_overwrite(10, [](char* p, size_t n) { return n + 100; });
  std::printf("%zu %c\n", s.size(), s[50]);
}
