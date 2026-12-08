// expect: a thread given something it does not own is not allowed in Safe C++
// A guarded is shared by threads only when what it holds may move between
// them: a std::function may hold state shared with this thread.
#include <safe/guarded.hpp>
#include <functional>
#include <memory>
#include <thread>
int main() {
  auto g = std::make_shared<safe::guarded<std::function<int()>>>();
  std::jthread t([g] {
    auto l = g->lock();
    l.get() = [] { return 1; };
  });
  return 0;
}
