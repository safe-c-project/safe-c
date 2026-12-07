// A local const char array initialized from a literal is a C string: std::string
// copies it, std::string_view borrows it, and spans and range-for see all of it.
#include <cstdio>
#include <span>
#include <string>
#include <string_view>
int count(std::span<const char> s) {
  int n = 0;
  for (char c : s)
    n += c == 'l';
  return n;
}
struct Table {
  int a[4] = {1, 2, 3, 4};
  int sum() const {
    int t = 0;
    for (int x : std::span<const int>(a))
      t += x;
    return t;
  }
};
int main() {
  const char buf[] = "hello, world!";
  std::string s{buf};
  std::string_view sv(buf);
  std::puts(buf);
  if (s.size() != 13 || sv != s || std::string_view(buf, 5) != "hello")
    return 1;
  std::span<const char> all = buf;
  int n = 0;
  for (char c : buf)
    n += c == 'o';
  Table t;
  return all.size() == 14 && n == 2 && count(buf) == 3 && t.sum() == 10 ? 0 : 1;
}
