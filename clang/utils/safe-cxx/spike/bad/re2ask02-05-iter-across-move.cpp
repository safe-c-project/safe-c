// Ask 02: an iterator into a moved-from owner.
#include <ownspanvec.h>
#include <utility>
int main() {
  ownspanvec<int> a(2);
  auto it = a.begin();
  ownspanvec<int> b(std::move(a));
  b.clear();
  return *it;
}
