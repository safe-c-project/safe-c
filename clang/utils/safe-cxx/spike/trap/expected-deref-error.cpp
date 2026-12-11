// Reading the value of an expected that holds an error stops at run time.
#include <expected>
#include <string>
std::expected<int, std::string> parse(const std::string &s) {
  if (s.empty())
    return std::unexpected(std::string("empty"));
  return (int)s.size();
}
int main() { return *parse(""); }
