// Ask 02: a function taking the owner by non-const reference inside the loop.
#include <ownspanvec.h>
#include <utility>
void grow(ownspanvec<int> &v) { v.push_back(1); }
int main() {
  ownspanvec<int> a(1);
  int s = 0;
  for (auto it = a.begin(); it != a.end(); ++it) {
    grow(a);
    s += *it;
    break;
  }
  return s;
}
