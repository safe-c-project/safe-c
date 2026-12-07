// expect: the range-for loop's iterator points into 'b', which a later call may move or fr
// A non-const call in the loop body of a checked wrapper still invalidates.
#include <vector>
struct bag {
  std::vector<int> v;
  auto begin() { return v.begin(); }
  auto end() { return v.end(); }
  void add(int x) { v.push_back(x); }
};
int sum(bag &b) {
  int s = 0;
  for (int x : b) {
    s += x;
    b.add(x);
  }
  return s;
}
