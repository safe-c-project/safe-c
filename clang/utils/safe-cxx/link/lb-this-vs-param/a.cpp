#include <vector>
struct G {
  int k = 0;
  const int &get(const std::vector<int> &v) const [[clang::lifetimebound]];
};
std::vector<int> make() { return std::vector<int>(100, 7); }
int main() {
  G g;
  const int &r = g.get(make());
  return r == 7 ? 0 : 1;
}
