// expect: 'e' points into 'a', which a later call may move or free before 'e' is used
// Ask 02: end() kept across clear().
#include <ownspanvec.h>
#include <utility>
int main() {
  ownspanvec<int> a(3);
  auto e = a.end();
  a.clear();
  return *(e - 1);
}
