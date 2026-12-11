// expect: local variable 'e' does not live long enough
#include <cstdio>
#include <stdexcept>
#include <string>
int main() {
  const char *w = "x";
  try {
    throw std::runtime_error(std::string(100, 'a'));
  } catch (std::exception &e) {
    w = e.what();
  }
  std::puts(w);
}
