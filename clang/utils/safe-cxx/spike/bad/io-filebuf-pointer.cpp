// expect: raw pointer passed to unchecked library function 'operator<<'; only a string lit
// A stream's raw buffer pointer handed to another stream.
#include <fstream>
#include <sstream>
int main() {
  std::ostringstream out;
  {
    std::ifstream in("/etc/hosts");
    out << in.rdbuf();
  }
  return 0;
}
