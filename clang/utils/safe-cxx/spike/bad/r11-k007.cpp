// expect: reading a member that is not built yet
#include <string>
#include <vector>
struct B {
  std::vector<int> c;
  B(const std::vector<int> &x) : c(x) {}
};
struct D : B {
  std::vector<int> s;
  D() : B(s), s{1} {}
};
struct Junk {
  std::vector<int> a;
  std::vector<int> b;
};
int dirty() {
  Junk j{std::vector<int>(100, 1), std::vector<int>(100, 2)};
  return j.b[1];
}
int use() {
  D d;
  return d.c.size();
}
int main() {
  int a = 0;
  for (int i = 0; i < 40000; ++i)
    a += dirty();
  return use() + (a & 1);
}
