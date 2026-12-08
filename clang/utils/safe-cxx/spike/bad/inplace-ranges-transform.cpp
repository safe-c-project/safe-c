// expect: which a later call may move or free
// Safe, but refused on purpose: the exemption that let ranges::transform(X,
// X.begin(), op) keep borrows into X was removed (exemption audit; it had a
// past hole). Write std::transform(X.begin(), X.end(), X.begin(), op).
#include <algorithm>
#include <string>
#include <vector>
int main() {
  std::string s = "abc";
  std::ranges::transform(s, s.begin(), [](char c) { return (char)(c + 1); });
  std::vector<int> v{1, 2, 3};
  auto it = v.begin();
  std::ranges::transform(v, v.begin(), [](int x) { return x * 2; });
  return (s != "bcd") + (*it != 2);
}
