// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
#include <vector>
int main() {
  std::vector<int> v{1};
  auto it = std::begin(v);
  v.push_back(2);
  return *it;
}
