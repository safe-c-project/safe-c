// expect: a thread given something it does not own
// A const unique_ptr<int> still gives int&: two readers of this rw_guarded
// could both write *p under the shared lock, so it may not be shared.
#include <safe/rw_guarded.hpp>
#include <memory>
#include <thread>
int main() {
  auto g = std::make_shared<const safe::rw_guarded<std::unique_ptr<int>>>(
      std::make_unique<int>(0));
  std::jthread t([g] {
    auto r = g->read();
    *r.get() += 1;
  });
  auto r = g->read();
  *r.get() += 1;
  return 0;
}
