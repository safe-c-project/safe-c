// Ask 02: a reference from *begin() ends at push_back.
#include <ownspanvec.h>
#include <utility>
int main() {
  ownspanvec<int> a(1);
  int &r = *a.begin();
  a.push_back(2);
  return r;
}
