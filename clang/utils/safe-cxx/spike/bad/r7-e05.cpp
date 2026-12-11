// expect: an __unsafe function that returns a reference, pointer or view without saying what it borrows from
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#define L "hello world long string past sso buffer"
__unsafe std::vector<int> &pool() {
  static std::vector<int> p{1};
  return p;
}
int main() {
  for (int &x : pool()) {
    pool().clear();
    pool().shrink_to_fit();
    std::printf("%d\n", x);
  }
}
