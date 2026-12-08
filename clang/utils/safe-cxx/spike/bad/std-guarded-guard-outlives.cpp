// expect: 'l' points into 'o', which a later call may move or free before 'l' is used
// The guarded is destroyed (its mutex too) while the guard still holds it.
#include <safe/guarded.hpp>
#include <optional>
int main() {
  std::optional<safe::guarded<int>> o;
  o.emplace(1);
  auto l = o->lock();
  o.reset();
  return l.get();
}
