// expect: 'y' points into 'vv', which a later call may move or free before 'y' is used
#include <cstdio>
#include <vector>
int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  const int &y = vv[0][0];
  auto it = vv.begin();
  for (int i = 0; i < 100; i++)
    (*it).push_back(i);
  std::printf("%d\n", y);
}
