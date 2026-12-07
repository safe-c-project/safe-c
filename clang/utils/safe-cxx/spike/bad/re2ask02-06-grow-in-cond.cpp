// expect: 'it' points into 'a', which a later call may move or free before 'it' is used
// Ask 02: a non-const call in the loop condition that is not begin()/end().
#include <ownspanvec.h>
#include <utility>
int main() {
  ownspanvec<int> a(1);
  int s = 0;
  for (auto it = a.begin(); (a.push_back(0), it != a.end()); ++it) {
    s += *it;
    if (s >= 0)
      break;
  }
  return s;
}
