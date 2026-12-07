// expect: reading a member that is not built yet
#include <string>
#include <vector>
struct B {
  std::string c;
  B(const std::string &x) : c(x) {}
};
struct D : B {
  std::string s;
  D() : B(s), s("hi") {}
  D(int n) : B("a"), s(n, 'b') {}
};
int main() {
  std::vector<D> ds;
  ds.reserve(1);
  ds.emplace_back(5000);
  ds.pop_back();
  ds.emplace_back();
  return ds[0].c.size() == 5000 ? ds[0].c[100] : 0;
}
