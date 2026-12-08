// Folds into owning values, and addresses parsed by safe::address::parse.
#include <numeric>
#include <string>
#include <vector>
#include <safe/address.hpp>
int main() {
  std::vector<std::string> v{"a", "b", "c"};
  std::string all = std::accumulate(v.begin(), v.end(), std::string());
  std::vector<int> n{1, 2, 3};
  int t = std::reduce(n.begin(), n.end(), 0);
  auto a = safe::address::parse("127.0.0.1", 0);
  auto a6 = safe::address::parse("::1", 0);
  return (all == "abc" && t == 6 && a && a6) ? 0 : 1;
}
