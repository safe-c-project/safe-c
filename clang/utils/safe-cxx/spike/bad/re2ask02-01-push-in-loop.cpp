// expect: 'it' points into 'a', which a later call may move or free before 'it' is used
// Ask 02 relaxation: begin()/end() without const twins no longer end borrows;
// push_back still does.
#include <ownspanvec.h>
#include <utility>
int main() {
  ownspanvec<int> a(2);
  int s = 0;
  for (auto it = a.begin(); it != a.end(); ++it) {
    a.push_back(1);
    s += *it;
    if (s > 0)
      break;
  }
  return s;
}
