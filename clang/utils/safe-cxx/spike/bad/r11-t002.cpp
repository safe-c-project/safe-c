// expect: variable 'r' is uninitialized when used within its own initialization
#include <string>
#include <string_view>
int dirty() {
  std::string s(100, 'x');
  std::string_view q = s;
  return q[1];
}
int use() {
  std::string s;
  int n = 0;
  for (std::string_view r = r; n < 1; ++n)
    return r.size() > 5 ? r[5] : 0;
  return 0;
}
int main() {
  int a = 0;
  for (int i = 0; i < 40000; ++i)
    a += dirty();
  return use() + (a & 1);
}
