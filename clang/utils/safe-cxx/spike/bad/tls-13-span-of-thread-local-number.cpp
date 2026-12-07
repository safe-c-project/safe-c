// expect: a raw pointer handed to std::span
// A one-element span over a thread_local number, sent to another thread.
#include <span>
#include <thread>
thread_local int x = 0;
int main() {
  std::span<int, 1> s(&x, 1);
  std::jthread t([s] {
    for (int i = 0; i < 1000; ++i)
      s[0] = s[0] + 1;
  });
  for (int i = 0; i < 1000; ++i)
    x = x + 1;
  return 0;
}
