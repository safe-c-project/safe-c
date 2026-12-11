// expect: a thread given something it does not own
// A reference to the main thread's thread_local handed to another thread races.
#include <functional>
#include <thread>
thread_local int x = 0;
void bump(int &r) {
  for (int i = 0; i < 1000; ++i)
    r = r + 1;
}
int main() {
  std::jthread t(bump, std::ref(x));
  for (int i = 0; i < 1000; ++i)
    x = x + 1;
  return 0;
}
