// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/46003b4ab564b2abcd8470035fc324fe36aa8c75
// cause: CVE-2019-3561: a negative offset plus the needle length can be positive, which searches past the end of the string
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

// Finds the last match that ends at or before 'length'.
int rfind(const std::vector<char> &text, int length, const std::string &needle) {
  const int size = static_cast<int>(needle.size());
  for (int start = length - size; start >= 0; start--) {
    int i = size - 1;
    while (i >= 0 && text[static_cast<std::size_t>(start + i)] == needle[static_cast<std::size_t>(i)]) i--;
    if (i < 0) return start;
  }
  return -1;
}

int string_rfind(const std::vector<char> &input, const std::string &needle, int pos) {
  const int length = static_cast<int>(input.size());
  if (pos < -length || pos > length) return -1;
  if (pos >= 0) return rfind(input, length, needle);
  return rfind(input, length + pos + static_cast<int>(needle.size()), needle);
}

int main() {
  std::vector<char> text;
  for (char c : std::string("abcabc")) text.push_back(c);
  text.shrink_to_fit();
  std::printf("%d\n", string_rfind(text, std::string("bca"), -5));
  std::printf("%d\n", string_rfind(text, std::string("zzzz"), -1));
}
