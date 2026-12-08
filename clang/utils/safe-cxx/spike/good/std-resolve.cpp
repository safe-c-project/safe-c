// safe::resolve (safe-cxx-std): getaddrinfo's list walked in the header,
// addresses returned by value with the port set.
// run:
#include <netinet/in.h>
#include <sys/socket.h>
#include <safe/net.hpp>
#include <vector>

int main() {
  auto v4 = safe::resolve("127.0.0.1", 8080);
  auto v6 = safe::resolve("::1", 8080);
  if (!v4 || !v6 || v4.value().empty() || v6.value().empty())
    return 1;
  std::vector<sockaddr_storage> a = v4.value();
  if (a[0].ss_family != AF_INET || safe::address_length(a[0]) != sizeof(sockaddr_in))
    return 2;
  if (v6.value()[0].ss_family != AF_INET6)
    return 3;
  return 0;
}
