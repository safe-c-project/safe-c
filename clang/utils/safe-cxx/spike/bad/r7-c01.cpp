// expect: 'sv' points into 'str', which a later call may move or free before 'sv' is used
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
struct [[gsl::Pointer]] S {
  std::string &s;
  S(std::string &x) : s(x) {}
  void big() const { s.assign(300, (char)120); }
};
int main() {
  std::string str(L);
  S w(str);
  std::string_view sv(str);
  w.big();
  std::printf("%c\n", sv.at(0));
}
