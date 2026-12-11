// The classic locale, a copy of it, and imbuing a stream this code owns.
#include <locale>
#include <sstream>
#include <string>
int main() {
  std::stringstream ss;
  std::locale loc = std::locale::classic();
  std::locale copy = loc;
  ss.imbue(copy);
  ss.imbue(std::locale::classic());
  ss << 1.5;
  return ss.str() != "1.5" || copy != loc || loc.name() != "C";
}
