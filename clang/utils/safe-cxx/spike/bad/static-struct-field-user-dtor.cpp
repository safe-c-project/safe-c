// expect: a static or global whose destructor may run user code
// A field whose type has a user destructor runs it when the outer static dies.
#include <string>
struct Inner {
  std::string s;
  ~Inner() {}
};
struct Outer {
  Inner in;
  double v = 0;
};
static const Outer kO{{"x"}, 1.0};
int main() { return (int)kO.v - 1; }
