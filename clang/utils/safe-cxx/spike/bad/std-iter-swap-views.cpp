// Swapping views between two vectors could move a short-lived borrow into
// the longer-lived vector (issue #146).
// expect: handing an iterator or span that can write views to the library
#include <algorithm>
#include <string_view>
#include <vector>
void f(std::vector<std::string_view> &a, std::vector<std::string_view> &b) {
  std::iter_swap(a.begin(), b.begin());
}
