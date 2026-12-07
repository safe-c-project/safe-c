// A thread_local number is per thread: no race, and a write frees nothing a
// borrow could point at.
#include <thread>
thread_local int calls = 0;
enum class Mode { Idle, Busy };
thread_local Mode mode = Mode::Idle;
int next_id() {
  thread_local unsigned long id = 0;
  return static_cast<int>(++id);
}
void bump() { ++calls; }
void work() {
  mode = Mode::Busy;
  for (int i = 0; i < 1000; ++i) {
    bump();
    next_id();
  }
}
int main() {
  {
    std::jthread a(work), b(work);
  }
  const int &r = calls;
  bump();
  return r == 1 && next_id() == 1 && mode == Mode::Idle ? 0 : 1;
}
