// expect: a thread given something it does not own
#include <thread>
#include <memory>
struct S { std::unique_ptr<int> u; };
int main() {
  auto p = std::make_shared<const S>(S{std::make_unique<int>(0)});
  std::jthread a([p] { for (int i = 0; i < 1000; i++) *p->u += 1; });
  std::jthread b([p] { for (int i = 0; i < 1000; i++) *p->u += 1; });
  return 0;
}
