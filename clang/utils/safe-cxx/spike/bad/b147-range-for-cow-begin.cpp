// expect: the range-for loop's iterator points into 'c', which a later call may move or fr
// A checked begin() that does more than hand out an iterator (a copy-on-write
// container detaches here) keeps invalidating.
#include <vector>
struct cow {
  std::vector<int> v;
  void detach() { v.reserve(100); }
  auto begin() {
    detach();
    return v.begin();
  }
  auto end() { return v.end(); }
};
int sum(cow &c) {
  int s = 0;
  for (int x : c)
    s += x;
  return s;
}
