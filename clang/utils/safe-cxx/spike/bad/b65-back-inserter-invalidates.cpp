// expect: 'r' points into 'w', which a later call may move or free before 'r' is used
#include <algorithm>
#include <iterator>
#include <vector>
int f(std::vector<int> &w, const std::vector<int> &a) {
  if (w.empty())
    return 0;
  int &r = w[0];
  std::copy(a.begin(), a.end(), std::back_inserter(w));
  return r;
}
