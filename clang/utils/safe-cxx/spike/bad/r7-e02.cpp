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
  std::vector<int> &a = pool();
  std::vector<int> &b = pool();
  int &r = a.front();
  for (int i = 0; i < 100; i++)
    b.push_back(i);
  std::printf("%d\n", r);
}
