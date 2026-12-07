// expect: a monitor method that returns a borrow or a shared object
#include <thread>
#include <memory>
#include <mutex>
#include <tuple>
class M {
  std::mutex m;
  std::tuple<std::shared_ptr<int>> v{std::make_shared<int>(0)};
public:
  std::tuple<std::shared_ptr<int>> get() { std::scoped_lock l(m); return v; }
};
int main() {
  auto p = std::make_shared<M>();
  std::jthread a([p] { auto q = std::get<0>(p->get()); for (int i = 0; i < 1000; i++) *q += 1; });
  std::jthread b([p] { auto q = std::get<0>(p->get()); for (int i = 0; i < 1000; i++) *q += 1; });
}
