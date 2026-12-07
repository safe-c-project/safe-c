// expect: an __unsafe function that returns a reference, pointer or view without saying what it borrows from
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
__unsafe std::span<int> f(std::span<int> s, std::vector<int> &w) {
  return std::span<int>(w);
}
int main() {
  std::vector<int> v{1}, w{2};
  std::span<int> s = f(v, w);
  for (int i = 0; i < 100; i++)
    w.push_back(i);
  std::printf("%d\n", s.front());
}
