// expect: 'r' points into 'm', which a later call may move or free before 'r' is used
#include <array>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

int main() {
  std::map<int, std::vector<int>> m;
  m[1].assign(4, 1);
  int &r = m[1][0];
  for (auto &[k, w] : m)
    w.assign(1000, 2);
  std::printf("%d\n", r);
}
