// expect: a static or global whose destructor may run user code
#include <cstdio>
#include <memory>
#include <string>
#include <variant>
extern const std::string late;
struct B {
  virtual ~B() = default;
};
struct U : B {
  ~U() override { std::printf("%s\n", late.c_str()); }
};
struct P {
  int x = 0;
};
struct Q : P {
  ~Q() {
    std::string copy = late;
    std::printf("%d\n", (int)copy.size());
  }
};
const std::shared_ptr<const P> g = std::make_shared<const Q>();
const std::string late = "hello world long string here!! and then some";
int main() { return 0; }
