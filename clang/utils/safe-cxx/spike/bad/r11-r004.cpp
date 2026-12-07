// expect: field 's' is uninitialized when used here
#include <string>
#include <vector>
struct C {
  std::string c;
  C(const std::string &x) : c(x) {}
};
struct D : C {
  std::string s;
  D() : C(std::string(s)), s("hi") {}
  D(int n) : C("a"), s(n, 'b') {}
};
int main() {
  std::vector<D> v;
  v.reserve(1);
  v.emplace_back(5000);
  v.pop_back();
  v.emplace_back();
  return v[0].c.size() == 5000 ? 7 : 3;
}
