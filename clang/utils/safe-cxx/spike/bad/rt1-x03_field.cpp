// expect: a const view of a std::shared_ptr that has a mutable owner
#include <thread>
#include <memory>
#include <atomic>
struct S { int n = 0; };
int main() {
  auto x = std::make_shared<S>();
  std::shared_ptr<const S> c = x;
  auto out = std::make_shared<std::atomic<int>>(0);
  std::jthread a([c, out] { for (int i = 0; i < 1000; i++) out->store(c->n); });
  for (int i = 0; i < 1000; i++) x->n += 1;
}
