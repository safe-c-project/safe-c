// expect: stack memory associated with local variable 'e' is returned
#include <stdexcept>
#include <string>
const char *f() {
  try {
    throw std::runtime_error(std::string(100, 'x'));
  } catch (const std::exception &e) {
    return e.what();
  }
  return "";
}
int main() { return *f(); }
