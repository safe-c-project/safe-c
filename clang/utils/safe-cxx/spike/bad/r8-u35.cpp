// expect: an override that borrows from other parameters than the method it overrides
#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#define L "hello world long string past sso buffer"
#define CAT(a, b) a##b
#define LB [[CAT(cla, ng)::lifetimebound]]
struct B {
  virtual const int &get(const std::vector<int> &a LB,
                         const std::vector<int> &b) const {
    return a[0];
  }
};
struct D : B {
  const int &get(const std::vector<int> &a,
                 const std::vector<int> &b LB) const override {
    return b[0];
  }
};
int main() {
  D d;
  const B &r = d;
  std::vector<int> a{1}, b{2};
  const int &x = r.get(a, b);
  for (int i = 0; i < 100; i++)
    b.push_back(i);
  std::printf("%d\n", x);
}
