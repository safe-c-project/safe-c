// expect: base class 'C' is uninitialized when used here to access 'C::x'
#include <string>
struct C {
  std::string x = "hi";
};
struct B {
  std::string c;
  B(const std::string &k) : c(k) {}
};
struct D : B, C {
  D() : B(x), C() {}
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
  D d;
  return d.c.size();
}
int main() {
  int a = 0;
  for (int i = 0; i < 40000; ++i)
    a += dirty();
  return use() + (a & 1);
}
