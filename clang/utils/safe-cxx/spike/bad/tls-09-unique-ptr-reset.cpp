// expect: a static or global whose destructor may run user code
// A thread_local owner reset by a hidden call under a borrow of its pointee.
#include <memory>
thread_local std::unique_ptr<int> box = std::make_unique<int>(1);
void drop() { box.reset(); }
int main() {
  const int &r = *box;
  drop();
  return r;
}
