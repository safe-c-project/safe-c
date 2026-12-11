// expect: std::reference_wrapper
// A reference_wrapper to a thread_local moved into another thread.
#include <functional>
#include <thread>
thread_local int x = 0;
void bump(std::reference_wrapper<int> r) {
  for (int i = 0; i < 1000; ++i)
    r.get() = r.get() + 1;
}
int main() {
  std::jthread t(bump, std::reference_wrapper<int>(x));
  for (int i = 0; i < 1000; ++i)
    x = x + 1;
  return 0;
}
