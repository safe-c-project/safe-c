// expect: a static or global whose destructor may run user code
#include <string>
const std::string &name() {
  static const std::string s(100, 'x');
  return s;
}
struct G {
  int n = 0;
  ~G() { n = name()[50]; }
};
const G g;
int main() { return (int)name().size() - 100; }
