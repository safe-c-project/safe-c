// Taking the write lock while this thread holds the read lock would
// deadlock (and std::shared_mutex makes it undefined): synchronized stops
// the program instead.
#include <safe/synchronized.hpp>
int main() {
  safe::synchronized<int> g(0);
  auto r = g.read();
  auto w = g.write();
  return r.get() + w.get();
}
