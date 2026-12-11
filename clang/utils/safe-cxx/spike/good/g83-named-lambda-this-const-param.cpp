// A named lambda may capture this in a const method and const reference
// parameters: read-only borrows that outlive it.
#include <string>
#include <vector>
struct Parser {
  std::string prefix = "-";
  bool legal(char c) const {
    auto is_prefix = [this](char x) { return prefix.find(x) != std::string::npos; };
    return is_prefix(c);
  }
};
int count(const std::vector<std::string> &names) {
  int n = 0;
  auto bump = [&](int k) { n += k + static_cast<int>(names.size()); };
  bump(1);
  return n;
}
