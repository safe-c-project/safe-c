// A unary transform whose output is its own input's begin() writes each
// result over the element it read: no overlap, no write past the end.
// The ranges form, transform(X, X.begin(), op), is refused on purpose
// (bad/inplace-ranges-transform.cpp).
#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <vector>
int main() {
  std::string s = "abc";
  std::transform(s.begin(), s.end(), s.begin(), [](char c) { return (char)(c + 1); });
  std::transform(s.begin(), s.end(), s.begin(), [](char c) { return (char)(c - 1); });
  std::vector<int> v{1, 2, 3};
  std::transform(v.begin(), v.end(), v.begin(), [](int x) { return x * 2; });
  std::array<int, 3> a{1, 2, 3};
  std::transform(a.begin(), a.end(), a.begin(), [](int x) { return x + 1; });
  std::vector<std::string> words{"a", "b"};
  std::transform(words.begin(), words.end(), words.begin(),
                 [](const std::string& w) { return w + w; });
  return (s != "abc") + (v[1] != 4) + (a[2] != 4) + (words[1] != "bb");
}
