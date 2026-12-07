// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Printing a reference into a vector after push_back may have freed it.
#include <print>
#include <vector>

int main() {
  std::vector<int> v{1};
  int &r = v[0];
  v.push_back(2);
  std::println("{}", r);
}
