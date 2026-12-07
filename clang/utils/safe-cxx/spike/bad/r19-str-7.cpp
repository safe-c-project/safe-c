// expect: resize_and_overwrite
#include <string>
#include <cstdio>
int main() {
  std::string s;
  s.reserve(40);
  s.resize_and_overwrite(10, [](char*, size_t n) { return n * 20; });
  std::string t = s;
  std::printf("%zu\n", t.size());
}
