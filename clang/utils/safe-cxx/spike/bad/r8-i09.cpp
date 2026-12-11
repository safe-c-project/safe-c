// expect: 'it' points into 'vec', which a later call may move or free before 'it' is used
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
struct [[gsl::Pointer]] W {
  std::vector<int> &v;
  W(std::vector<int> &a) : v(a) {}
  std::vector<int>::iterator begin() const { return v.begin(); }
};
int main() {
  std::vector<int> vec{1, 2};
  W w(vec);
  std::vector<int>::iterator it = w.begin();
  for (int i = 0; i < 100; i++)
    vec.push_back(i);
  std::printf("%d\n", *it);
}
