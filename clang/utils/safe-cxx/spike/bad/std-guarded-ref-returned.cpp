// expect: stack memory associated with local variable 'l' is returned
// The reference is returned after the guard's destructor has unlocked.
#include <safe/guarded.hpp>
int &value(const safe::guarded<int> &g) {
  auto l = g.lock();
  return l.get();
}
int main() {
  safe::guarded<int> g(1);
  return value(g);
}
