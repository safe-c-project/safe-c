// expect: a static or global whose destructor may run user code
// A unique_ptr field may own a class whose destructor runs user code.
#include <memory>
struct Holder {
  std::unique_ptr<int> p;
};
static const Holder kH{};
int main() { return kH.p ? 1 : 0; }
