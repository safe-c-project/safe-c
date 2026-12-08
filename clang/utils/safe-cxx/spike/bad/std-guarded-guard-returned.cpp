// expect: stack memory associated with local variable 'm' is returned
// The guard would unlock a mutex that died with m.
#include <safe/guarded.hpp>
safe::guard<int> lock_local() {
  safe::guarded<int> m(1);
  return m.lock();
}
int main() { return lock_local().get(); }
