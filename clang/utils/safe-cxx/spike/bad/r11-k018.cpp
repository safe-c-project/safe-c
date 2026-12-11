// expect: variable 'd' is uninitialized when used within its own initialization
#include <string>
struct S {
  std::string c;
  std::string s;
  S(const S &o) : c(o.c), s(o.s) {}
  S() : c("a"), s("b") {}
};
struct Junk {
  std::string a;
  std::string b;
};
int dirty() {
  Junk j{std::string(100, 'a'), std::string(100, 'b')};
  return j.b[1];
}
int use() {
  S d(d);
  return d.c.size();
}
int main() {
  int a = 0;
  for (int i = 0; i < 40000; ++i)
    a += dirty();
  return use() + (a & 1);
}
