// expect: raw pointer passed to unchecked library function 'basic_string'; only a strin
// getenv straight into a std::string: null when the variable is unset.
#include <cstdlib>
#include <string>
int main() {
  std::string s = std::getenv("SAFECXX_UNSET");
  return (int)s.size();
}
