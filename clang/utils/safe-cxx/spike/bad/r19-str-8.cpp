// expect: resize_and_overwrite
#include <string>
#include <cstdio>
int main() {
  std::string s(100, 'a');
  s.resize_and_overwrite(200, [](char*, size_t) { return size_t(0); });
  s.resize_and_overwrite(5, [](char*, size_t n) { return n + 4000; });
  std::printf("%zu %d\n", s.size(), s.back());
}
