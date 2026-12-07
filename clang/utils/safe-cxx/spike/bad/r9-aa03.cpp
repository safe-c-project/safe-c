// expect: 'sv' points into 'vs', which a later call may move or free before 'sv' is used
#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#define L "hello world long string past sso buffer"
#define CAT(a, b) a##b
#define LB [[CAT(cla, ng)::lifetimebound]]
struct [[gsl::Pointer]] N {
  std::span<std::string> sp;
  N(std::span<std::string> a) : sp(a) {}
  std::string_view first() const { return sp[0]; }
  std::string &at0() const { return sp[0]; }
  void grow() const {
    for (int i = 0; i < 5; i++)
      sp[0] += L;
  }
};
int main() {
  std::vector<std::string> vs{L};
  N n(vs);
  std::string &a = n.at0();
  std::string_view sv = vs.front();
  a += L;
  a += L;
  std::printf("%c\n", sv.at(0));
}
