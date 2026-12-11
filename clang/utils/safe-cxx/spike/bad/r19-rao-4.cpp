// expect: resize_and_overwrite
#include <string>
#include <cstdio>
int main() {
  std::string s;
  s.resize_and_overwrite(0, [](char* p, size_t n) { return n; });
  std::string t = "abc";
  t.resize_and_overwrite(3, [](char* p, size_t n) { return size_t(-1); });
  std::printf("%zu\n", t.size());
}
