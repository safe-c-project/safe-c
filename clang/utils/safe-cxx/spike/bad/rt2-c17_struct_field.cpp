// expect: a const view of a std::shared_ptr that has a mutable owner
#include <thread>
#include <memory>
struct S { int x = 0; int y = 0; };
std::shared_ptr<S> id(std::shared_ptr<S> p) { return p; }
int main() {
  auto sp = std::make_shared<S>();
  std::shared_ptr<const S> c = id(sp);
  {
    std::jthread t([c]() { for (int i = 0; i < 1000; i++) { volatile int v = c->x; (void)v; } });
    for (int i = 0; i < 1000; i++) sp->x += 1;
  }
  return 0;
}
