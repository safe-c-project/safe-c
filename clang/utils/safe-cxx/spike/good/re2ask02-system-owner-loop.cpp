// Ask 02: a hand-written loop over a system-header owner whose begin() and
// end() have no const twins; range-for already trusts them not to move the
// elements.
#include <ownspanvec.h>
int sum() {
  ownspanvec<int> a(4);
  int s = 0;
  for (auto it = a.begin(); it != a.end(); ++it)
    s += *it;
  for (int &x : a)
    s += x;
  return s;
}
