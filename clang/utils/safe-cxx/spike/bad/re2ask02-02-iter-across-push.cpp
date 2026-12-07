// expect: 'it' points into 'a', which a later call may move or free before 'it' is used
// Ask 02: an iterator from non-const begin() ends at push_back.
#include <ownspanvec.h>
#include <utility>
int main() {
  ownspanvec<int> a(2);
  auto it = a.begin();
  a.push_back(7);
  return *it;
}
