// std::expected, std::source_location and std::this_thread::sleep_for.
#include <chrono>
#include <expected>
#include <source_location>
#include <string>
#include <thread>
std::expected<int, std::string> parse(const std::string &s) {
  if (s.empty())
    return std::unexpected(std::string("empty"));
  return (int)s.size();
}
int main() {
  auto r = parse("abc");
  int n = r.has_value() ? *r : 0;
  std::this_thread::sleep_for(std::chrono::milliseconds(1));
  auto loc = std::source_location::current();
  return n + (int)(loc.line() > 0) - 4;
}
