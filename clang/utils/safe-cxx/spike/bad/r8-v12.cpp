// expect: two fields of a view class borrowing one argument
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
template <class T> struct [[gsl::Pointer]] X {
  T &v;
  std::span<typename T::value_type> sp;
  X(T &a) : v(a), sp(a) {}
  void grow() const {
    for (int i = 0; i < 100; i++)
      v.push_back(1);
  }
  auto first() const { return sp[0]; }
};
int main() {
  std::vector<int> vec{1};
  X<std::vector<int>> x(vec);
  x.grow();
  std::printf("%d\n", x.first());
}
