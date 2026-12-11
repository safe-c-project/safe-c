// expect: 'r' points into 'p', which a later call may move or free before 'r' is used
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#define L "hello world long string past sso buffer"
struct [[gsl::Pointer]] V {
  std::string_view sv;
  V(std::string_view x) : sv(x) {}
  char first() const { return sv.at(0); }
};
struct [[gsl::Pointer]] W {
  std::vector<int> &v;
  W(std::vector<int> &x) : v(x) {}
  void grow() const {
    for (int i = 0; i < 100; i++)
      v.push_back(i);
  }
};
struct [[gsl::Pointer]] U {
  std::unique_ptr<int> &p;
  U(std::unique_ptr<int> &x) : p(x) {}
  void kill() const { p.reset(); }
};
int main() {
  auto p = std::make_unique<int>(4);
  U u(p);
  int &r = *p;
  u.kill();
  std::printf("%d\n", r);
}
