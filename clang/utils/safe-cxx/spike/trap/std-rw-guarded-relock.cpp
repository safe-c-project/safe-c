// Taking the write lock while this thread holds the read lock would
// deadlock (and std::shared_mutex makes it undefined): rw_guarded stops
// the program instead.
#include <safe/rw_guarded.hpp>
int main() {
  safe::rw_guarded<int> g(0);
  auto r = g.read();
  auto w = g.write();
  return r.get() + w.get();
}
