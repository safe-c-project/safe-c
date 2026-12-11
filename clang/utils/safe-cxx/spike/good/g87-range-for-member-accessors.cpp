// A checked container whose begin()/end() only hand out the member vector's
// iterators.
#include <vector>
struct bag {
  std::vector<int> v;
  auto begin() { return v.begin(); }
  auto end() { return v.end(); }
};
template <class T> struct tbag {
  std::vector<T> v;
  auto begin() { return v.begin(); }
  auto end() { return this->v.end(); }
};
int sum(bag &b, tbag<int> &t) {
  int s = 0;
  for (int x : b)
    s += x;
  for (int &x : t)
    x = s;
  return s;
}
