// expect: temporary object does not live long enough
#include <initializer_list>
#include <vector>
int main() {
  std::vector<std::initializer_list<int>> vl;
  vl.push_back({1, 2, 3});
  int t = 0;
  for (int x : vl[0])
    t += x;
  return t - 6;
}
