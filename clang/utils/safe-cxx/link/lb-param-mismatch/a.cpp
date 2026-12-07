#include <vector>
const int &pick(const int &a [[clang::lifetimebound]], const int &b);
std::vector<int> make() { return std::vector<int>(100, 7); }
int main() {
  std::vector<int> x(10, 1);
  const int &r = pick(x[0], make()[0]);
  return r == 7 ? 0 : 1;
}
