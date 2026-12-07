// A const array built from a brace list has no terminator.
#include <string>
int main() {
  const char buf[2] = {'h', 'i'};
  std::string s(buf);
  return (int)s.size();
}
