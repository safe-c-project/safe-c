// expect: a static or global whose destructor may run user code
#include <cstdio>
#include <memory>
#include <string>
extern const std::string late;
struct Del {
  Del() = default;
  Del(std::default_delete<int>) {}
  void operator()(int *) const { std::printf("%s\n", late.c_str()); }
};
const std::unique_ptr<int, Del> g = std::make_unique<int>(1);
const std::string late = "hello world long string here!! and then some";
int main() { return 0; }
