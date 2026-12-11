// getaddrinfo is not listed (its result is a list of raw pointers): an
// __unsafe function walks it and returns owned addresses, and checked code
// reads them.
// run:
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <cstring>
#include <print>
#include <string>
#include <vector>

__unsafe std::vector<sockaddr_storage> resolve(const std::string &host) {
  std::vector<sockaddr_storage> out;
  addrinfo hints{};
  hints.ai_flags = AI_NUMERICHOST;
  hints.ai_socktype = SOCK_STREAM;
  addrinfo *res = nullptr;
  if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0)
    return out;
  for (addrinfo *p = res; p; p = p->ai_next) {
    sockaddr_storage ss{};
    std::memcpy(&ss, p->ai_addr, p->ai_addrlen);
    out.push_back(ss);
  }
  freeaddrinfo(res);
  return out;
}

int main() {
  std::vector<sockaddr_storage> v4 = resolve("127.0.0.1"), v6 = resolve("::1");
  if (v4.empty() || v4[0].ss_family != AF_INET || v6.empty() || v6[0].ss_family != AF_INET6)
    return 1;
  std::println("{} {}", v4.size(), v6.size());
  return 0;
}
