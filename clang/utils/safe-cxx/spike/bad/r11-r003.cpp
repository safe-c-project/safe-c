// expect: base class 'A' is uninitialized when used here to access 'A::s'
#include <string>
#include <vector>
struct A {
  std::string s;
  A() {}
  A(int n) : s(n, 'b') {}
};
struct C {
  std::string c;
  C(const std::string &x) : c(x) {}
  C() : c("a") {}
};
struct D : A, virtual C {
  D() : A(), C(s) {}
  D(int n) : A(n), C() {}
};
int main() {
  std::vector<D> v;
  v.reserve(1);
  v.emplace_back(5000);
  v.pop_back();
  v.emplace_back();
  return v[0].c.size() == 5000 ? 7 : 3;
}
