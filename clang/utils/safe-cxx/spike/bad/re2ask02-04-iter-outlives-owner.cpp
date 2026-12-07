// expect: temporary object does not live long enough
// Ask 02: an iterator from begin() may not outlive the owner.
#include <ownspanvec.h>
#include <utility>
int main() {
  auto it = ownspanvec<int>(2).begin();
  return *it;
}
