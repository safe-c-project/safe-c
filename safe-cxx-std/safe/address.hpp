// safe::address: an IPv4 or IPv6 socket address, held by value. POSIX only.
//
// The socket calls take a sockaddr * and a length that must agree with the
// object behind the pointer; checked code can form neither. An address keeps
// the sockaddr_storage and its length together, and only this header and
// fd.hpp hand them to the kernel.
#pragma once
#include "config.hpp"
#include "result.hpp"

#if __has_include(<sys/socket.h>)
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <system_error>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

namespace safe {

class address;
namespace detail {
struct address_access;
}

// [[gsl::Owner]]: it borrows nothing, and checked code may call its members.
class SAFE_CXX_OWNER address {
public:
  // Empty: family() is AF_UNSPEC, and bind or connect on it fails.
  address() noexcept { std::memset(&ss_, 0, sizeof ss_); }

  // A numeric IPv4 ("127.0.0.1") or IPv6 ("::1") address, no brackets and no
  // names (use safe::resolve for those). Anything else is invalid_argument.
  SAFE_CXX_VOUCHED static result<address> parse(std::string_view ip,
                                                std::uint16_t port) {
    // inet_pton wants a NUL-terminated string; a string_view may not be one.
    std::string s(ip);
    address a;
    if (s.find(':') == std::string::npos) {
      sockaddr_in in{};
      in.sin_family = AF_INET;
      in.sin_port = htons(port);
      if (::inet_pton(AF_INET, s.c_str(), &in.sin_addr) != 1)
        return fail(std::errc::invalid_argument);
      a.set(&in, sizeof in);
    } else {
      sockaddr_in6 in6{};
      in6.sin6_family = AF_INET6;
      in6.sin6_port = htons(port);
      if (::inet_pton(AF_INET6, s.c_str(), &in6.sin6_addr) != 1)
        return fail(std::errc::invalid_argument);
      a.set(&in6, sizeof in6);
    }
    return a;
  }

  // AF_INET, AF_INET6, or AF_UNSPEC for an empty address.
  int family() const noexcept { return ss_.ss_family; }

  std::uint16_t port() const noexcept {
    switch (ss_.ss_family) {
    case AF_INET:
      return ntohs(in4().sin_port);
    case AF_INET6:
      return ntohs(in6().sin6_port);
    default:
      return 0;
    }
  }

  // "127.0.0.1:8080", "[::1]:8080"; "" for an empty address.
  std::string to_string() const {
    char ip[INET6_ADDRSTRLEN] = {};
    switch (ss_.ss_family) {
    case AF_INET:
      if (!::inet_ntop(AF_INET,
                       &in4().sin_addr,
                       ip, sizeof ip))
        return std::string();
      return std::string(ip) + ":" + std::to_string(port());
    case AF_INET6:
      if (!::inet_ntop(AF_INET6,
                       &in6().sin6_addr,
                       ip, sizeof ip))
        return std::string();
      return "[" + std::string(ip) + "]:" + std::to_string(port());
    default:
      return std::string();
    }
  }

  // Family, IP, port (and IPv6 scope). Not memcmp: BSD's getaddrinfo fills
  // sin_len, which parse leaves 0, and padding may differ.
  friend bool operator==(const address &a, const address &b) noexcept {
    if (a.family() != b.family() || a.port() != b.port())
      return false;
    switch (a.family()) {
    case AF_INET:
      return std::memcmp(&a.in4().sin_addr, &b.in4().sin_addr,
                         sizeof(in_addr)) == 0;
    case AF_INET6:
      return std::memcmp(&a.in6().sin6_addr, &b.in6().sin6_addr,
                         sizeof(in6_addr)) == 0 &&
             a.in6().sin6_scope_id == b.in6().sin6_scope_id;
    default:
      return true;
    }
  }
  friend bool operator!=(const address &a, const address &b) noexcept {
    return !(a == b);
  }

private:
  friend struct detail::address_access;
  const sockaddr_in &in4() const {
    return reinterpret_cast<const sockaddr_in &>(ss_);
  }
  const sockaddr_in6 &in6() const {
    return reinterpret_cast<const sockaddr_in6 &>(ss_);
  }
  void set(const void *p, socklen_t len) {
    std::memset(&ss_, 0, sizeof ss_);
    std::memcpy(&ss_, p, len);
    len_ = len;
  }
  sockaddr_storage ss_;
  socklen_t len_ = 0;
};

namespace detail {
// For the wrappers in fd.hpp and net.hpp only; checked code cannot call it.
struct address_access {
  static const sockaddr *ptr(const address &a) {
    return reinterpret_cast<const sockaddr *>(&a.ss_);
  }
  static socklen_t len(const address &a) { return a.len_; }
  // A sockaddr the kernel filled in, len bytes of it valid; a length past a
  // sockaddr_storage (a truncated result) is cut to it.
  static address from(const sockaddr_storage &ss, socklen_t len) {
    address a;
    if (len > sizeof ss)
      len = sizeof ss;
    a.set(&ss, len);
    return a;
  }
};
} // namespace detail

} // namespace safe
#endif
