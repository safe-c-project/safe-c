// expect: a thread given something it does not own
// A lambda capturing a reference to a thread_local runs on another thread.
#include <thread>
thread_local int x = 0;
int main() {
  int &r = x;
  std::jthread t([&r] {
    for (int i = 0; i < 1000; ++i)
      r = r + 1;
  });
  for (int i = 0; i < 1000; ++i)
    x = x + 1;
  return 0;
}
