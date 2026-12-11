// expect: 'r' points into 'arr', which a later call may move or free before 'r' is used
#include <array>
#include <vector>
int main() {
  std::array<std::vector<int>, 2> arr{std::vector<int>{1, 2, 3},
                                      std::vector<int>{4}};
  auto &[x, y] = arr;
  int &r = x[0];
  arr[0].clear();
  arr[0].shrink_to_fit();
  return r + y[0];
}
