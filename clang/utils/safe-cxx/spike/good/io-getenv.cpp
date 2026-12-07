// Reads environment variables into std::string.
// run:
#include <cstdio>
#include <cstdlib>
#include <string>
int main() {
  std::string home;
  if (const char *h = std::getenv("HOME"))
    home = h;
  std::string path;
  if (char *p = std::getenv("PATH")) {
    path = p;
    std::printf("PATH starts %.4s\n", p);
  }
  std::string none;
  if (const char *n = std::getenv("SAFECXX_SURELY_UNSET_VARIABLE"))
    none = n;
  std::printf("%zu %zu\n", home.size(), path.size());
  return none.empty() ? 0 : 1;
}
