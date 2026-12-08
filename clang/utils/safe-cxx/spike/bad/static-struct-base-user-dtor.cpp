// expect: a static or global whose destructor may run user code
// A base class destructor the user wrote runs too.
#include <string>
struct Base {
  std::string s;
  ~Base() {}
};
struct Derived : Base {
  int n = 0;
};
static const Derived kD{{"x"}, 1};
int main() { return kD.n - 1; }
