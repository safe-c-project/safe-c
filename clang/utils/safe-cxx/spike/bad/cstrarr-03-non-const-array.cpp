// expect: raw pointer passed to unchecked library function 'basic_string<0>'; only a strin
// A mutable array can lose its terminator through a span before the string reads it.
#include <span>
#include <string>
int main() {
  char buf[3] = "hi";
  std::span<char> s(buf);
  s[2] = 'x';
  std::string str(buf);
  return (int)str.size();
}
