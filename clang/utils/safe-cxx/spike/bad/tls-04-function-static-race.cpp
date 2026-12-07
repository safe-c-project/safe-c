// expect: a mutable global or static variable
// A function-local static (not thread_local) is shared by every thread.
#include <thread>
int next() {
  static int n = 0;
  return ++n;
}
void work() {
  for (int i = 0; i < 1000; ++i)
    next();
}
int main() {
  std::jthread a(work), b(work);
  return 0;
}
