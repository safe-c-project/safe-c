// safe::address (safe-cxx-std): numeric IPv4 and IPv6 text to an address
// and back, by value; anything else is invalid_argument.
// run:
#include <safe/address.hpp>
#include <string>
#include <system_error>
#include <vector>

int main() {
  auto v4 = safe::address::parse("127.0.0.1", 8080);
  if (!v4 || v4->family() != AF_INET || v4->port() != 8080 ||
      v4->to_string() != "127.0.0.1:8080")
    return 1;
  auto v6 = safe::address::parse("::1", 443);
  if (!v6 || v6->family() != AF_INET6 || v6->port() != 443 ||
      v6->to_string() != "[::1]:443")
    return 2;
  std::string text = "fe80::1";
  auto v6b = safe::address::parse(text, 0);
  if (!v6b || v6b->to_string() != "[fe80::1]:0")
    return 3;
  std::vector<std::string> bads = {"",         "localhost",    "1.2.3", "256.1.1.1",
                                   "::g",      "127.0.0.1:80", "[::1]"};
  for (const std::string &bad : bads) {
    auto r = safe::address::parse(bad, 1);
    if (r || r.error() != std::errc::invalid_argument)
      return 4;
  }
  safe::address empty;
  if (empty.family() != AF_UNSPEC || empty.port() != 0 ||
      !empty.to_string().empty() || empty == *v4)
    return 5;
  safe::address copy = *v4;
  if (copy != *v4)
    return 6;
  return 0;
}
