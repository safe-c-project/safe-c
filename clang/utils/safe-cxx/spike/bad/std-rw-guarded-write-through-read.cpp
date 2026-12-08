// expect: const_cast
// Writing through a reader's const T&: other readers hold the lock too.
#include <safe/rw_guarded.hpp>
int main() {
  safe::rw_guarded<int> g(0);
  auto r = g.read();
  const_cast<int &>(r.get()) = 1;
  return 0;
}
