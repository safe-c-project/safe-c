// expect: a field holding a raw pointer, reference or view
#include <string>
#include <string_view>
#include <vector>
struct S {
  std::vector<std::string_view> vs;
};
S mk(const std::string &s) {
  S r;
  r.vs.push_back(s);
  return r;
}
int main() {
  S x;
  {
    std::string s(100, 'a');
    x = mk(s);
  }
  return x.vs[0][5];
}
