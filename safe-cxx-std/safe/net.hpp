// safe::resolve: host and port to socket addresses. POSIX only.
//
// getaddrinfo returns a linked list of raw pointers that must be freed with
// freeaddrinfo; checked code can walk neither. resolve walks it here and
// returns safe::address values, ready for safe::connect or safe::bind.
#pragma once
#include "config.hpp"
#include "address.hpp"
#include "result.hpp"

#if __has_include(<netdb.h>)

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>

namespace safe {

namespace detail {
// getaddrinfo's EAI_* codes are not errno values: they get their own
// category, with gai_strerror's messages.
class gai_category_t final : public std::error_category {
public:
  const char *name() const noexcept override { return "getaddrinfo"; }
  std::string message(int ev) const override { return ::gai_strerror(ev); }
};
inline const std::error_category &gai_category() {
  static const gai_category_t c;
  return c;
}
} // namespace detail

// Every address of host (a name, or a numeric IPv4 or IPv6 address) for a
// TCP socket (or socktype) on port, in getaddrinfo's order.
SAFE_CXX_VOUCHED inline result<std::vector<address>>
resolve(const std::string &host, std::uint16_t port,
        int socktype = SOCK_STREAM) {
  addrinfo hints{};
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = socktype;
  hints.ai_flags = AI_NUMERICSERV;
  addrinfo *res = nullptr;
  std::string service = std::to_string(port);
  if (int rc = ::getaddrinfo(host.c_str(), service.c_str(), &hints, &res)) {
    if (rc == EAI_SYSTEM)
      return detail::last_error();
    return fail(std::error_code(rc, detail::gai_category()));
  }
  // Freed on every way out, a throwing push_back included.
  std::unique_ptr<addrinfo, void (*)(addrinfo *)> list(res, ::freeaddrinfo);
  std::vector<address> out;
  for (const addrinfo *p = list.get(); p; p = p->ai_next) {
    if (p->ai_addrlen > sizeof(sockaddr_storage) ||
        (p->ai_family != AF_INET && p->ai_family != AF_INET6))
      continue;
    sockaddr_storage ss{};
    std::memcpy(&ss, p->ai_addr, p->ai_addrlen);
    out.push_back(detail::address_access::from(ss, p->ai_addrlen));
  }
  return out;
}

} // namespace safe
#endif
