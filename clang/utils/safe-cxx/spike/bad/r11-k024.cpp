// expect: field 's' is uninitialized when used here
#include <string>
#include <vector>
struct S {
  std::string c;
  std::string s;
  S() : c([s = s] { return s; }()), s("hi") {}
  S(int n) : c("a"), s(n, 'b') {}
};
int main() {
  std::vector<S> v;
  v.reserve(1);
  v.emplace_back(5000);
  v.pop_back();
  v.emplace_back();
  return v[0].c.size() == 5000 ? 7 : 3;
}
