// expect: raw pointer passed to unchecked library function 'read'; only a string literal o
// istream::read past the end of the buffer.
#include <fstream>
#include <string>
int main() {
  std::ifstream in("/etc/hosts");
  std::string s(4, ' ');
  in.read(s.data(), 1000);
  return 0;
}
