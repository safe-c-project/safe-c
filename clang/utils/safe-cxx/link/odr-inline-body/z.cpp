#include "h.h"
std::vector<int> make() { return std::vector<int>(100, 7); }
int other(const int &a, const int &b);
int main() {
  int x = 1;
  const int &r = pick(x, make()[0]);
  return r + other(x, x) == 7 ? 0 : 1;
}
