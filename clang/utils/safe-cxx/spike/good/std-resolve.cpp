// safe::resolve (safe-cxx-std): getaddrinfo's list walked in the header,
// addresses returned as safe::address values with the port set.
// run:
#include <safe/address.hpp>
#include <safe/net.hpp>
#include <vector>

int main() {
  auto v4 = safe::resolve("127.0.0.1", 8080);
  auto v6 = safe::resolve("::1", 8080);
  if (!v4 || !v6 || v4->empty() || v6->empty())
    return 1;
  std::vector<safe::address> a = v4.value();
  if (a[0].family() != AF_INET || a[0].port() != 8080 ||
      a[0] != safe::address::parse("127.0.0.1", 8080).value())
    return 2;
  if (v6.value()[0].family() != AF_INET6 ||
      v6.value()[0].to_string() != "[::1]:8080")
    return 3;
  return 0;
}
