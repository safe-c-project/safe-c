// expect: variable 's' is uninitialized when used within its own initialization
#include <string>
int dirty() {
  std::string q(100, 'x');
  return q[1];
}
int use() {
  std::string s = s + "abc";
  return s.size();
}
int main() {
  int a = 0;
  for (int i = 0; i < 40000; ++i)
    a += dirty();
  return use() + (a & 1);
}
