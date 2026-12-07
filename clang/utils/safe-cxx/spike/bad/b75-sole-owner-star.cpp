// expect: 'r' points into 'a', which a later call may move or free before 'r' is used
#include <memory>
#include <vector>
int main() {
  auto a = std::make_shared<std::vector<int>>(3, 1);
  int& r = (*a)[0];
  (*a).push_back(4);
  return r;
}
