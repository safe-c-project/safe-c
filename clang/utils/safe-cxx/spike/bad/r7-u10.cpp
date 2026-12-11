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
__unsafe const int &f(std::shared_ptr<int> p) { return *p; }
int main() {
  auto p = std::make_shared<int>(5);
  const int &r = f(p);
  p.reset();
  std::printf("%d\n", r);
}
