// expect: a mutable global or static variable
// A thread_local array is not a number: stays refused, and the span it decays to can be sent.
#include <span>
#include <thread>
thread_local int a[4] = {};
int main() {
  std::span<int> s(a);
  std::jthread t([s] {
    for (int i = 0; i < 1000; ++i)
      s[0] = s[0] + 1;
  });
  for (int i = 0; i < 1000; ++i)
    a[0] = a[0] + 1;
  return 0;
}
