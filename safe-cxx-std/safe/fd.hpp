// safe::unique_fd: a file descriptor with one owner, closed once. POSIX only.
//
// A descriptor is an int anyone may copy, and close(int) on one copy leaves
// the others naming whatever open() or accept() reuses the number for next.
// Safe C++ refuses close(int) in checked code; a unique_fd closes its
// descriptor in its destructor, and the factories below are the only way to
// make one, so no two unique_fds share a number.
#pragma once
#include "config.hpp"

#include <cerrno>
#include <expected>
#include <string>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

namespace safe {

class unique_fd;
namespace detail {
struct fd_access;
}

// [[gsl::Owner]]: checked code tracks references into it as it does for a
// std container, so the int& from get() may not outlive it or a move from it.
class SAFE_CXX_OWNER unique_fd {
public:
  unique_fd() noexcept = default;
  unique_fd(const unique_fd &) = delete;
  unique_fd &operator=(const unique_fd &) = delete;
  unique_fd(unique_fd &&o) noexcept : fd_(std::exchange(o.fd_, -1)) {}
  unique_fd &operator=(unique_fd &&o) noexcept {
    if (this != &o)
      reset_to(std::exchange(o.fd_, -1));
    return *this;
  }
  ~unique_fd() { reset_to(-1); }

  // The descriptor, for the C calls Safe C++ allows (read, send, poll ...).
  // A reference, so that the borrow checker ties it to this object; the
  // number copied out of it is just a number, and closing it is refused.
  // Pure: it has no side effects, so send(fd.get(), b.data(), b.size(), 0)
  // keeps the buffer shape Safe C++ checks (no other argument may change b).
  [[gnu::pure]] const int &get() const SAFE_CXX_LIFETIMEBOUND { return fd_; }
  bool valid() const { return fd_ >= 0; }
  explicit operator bool() const { return fd_ >= 0; }

  // Gives up ownership: the caller closes the number (outside checked code).
  int release() { return std::exchange(fd_, -1); }
  // Closes now; the object is empty after.
  void reset() { reset_to(-1); }

private:
  explicit unique_fd(int fd) noexcept : fd_(fd) {}
  void reset_to(int fd) {
    if (fd_ >= 0)
      ::close(fd_);
    fd_ = fd;
  }
  friend struct detail::fd_access;
  int fd_ = -1;
};

namespace detail {
struct fd_access {
  // Not vouched: checked code cannot call it, so it cannot adopt a number
  // another unique_fd already owns.
  static unique_fd adopt(int fd) noexcept { return unique_fd(fd); }
};
inline std::unexpected<std::error_code> last_error() {
  return std::unexpected(std::error_code(errno, std::system_category()));
}
} // namespace detail

SAFE_CXX_VOUCHED inline std::expected<unique_fd, std::error_code>
socket(int domain, int type, int protocol = 0) {
  int fd = ::socket(domain, type, protocol);
  if (fd < 0)
    return detail::last_error();
  return detail::fd_access::adopt(fd);
}

SAFE_CXX_VOUCHED inline std::expected<unique_fd, std::error_code>
open(const std::string &path, int flags, mode_t mode = 0) {
  int fd = ::open(path.c_str(), flags, mode);
  if (fd < 0)
    return detail::last_error();
  return detail::fd_access::adopt(fd);
}

// The peer's address goes to addr, its length to len (always sized for a
// sockaddr_storage on the way in, so it cannot overrun addr).
SAFE_CXX_VOUCHED inline std::expected<unique_fd, std::error_code>
accept(const unique_fd &listener, sockaddr_storage &addr, socklen_t &len) {
  len = sizeof addr;
  int fd = ::accept(listener.get(), reinterpret_cast<sockaddr *>(&addr), &len);
  if (fd < 0)
    return detail::last_error();
  return detail::fd_access::adopt(fd);
}

SAFE_CXX_VOUCHED inline std::expected<unique_fd, std::error_code>
accept(const unique_fd &listener) {
  int fd = ::accept(listener.get(), nullptr, nullptr);
  if (fd < 0)
    return detail::last_error();
  return detail::fd_access::adopt(fd);
}

// The length of the address in ss, by its family (0 for an unknown one).
SAFE_CXX_VOUCHED inline socklen_t address_length(const sockaddr_storage &ss) {
  switch (ss.ss_family) {
  case AF_INET:
    return sizeof(sockaddr_in);
  case AF_INET6:
    return sizeof(sockaddr_in6);
  default:
    return 0;
  }
}

SAFE_CXX_VOUCHED inline std::expected<void, std::error_code>
bind(const unique_fd &fd, const sockaddr_storage &addr) {
  if (::bind(fd.get(), reinterpret_cast<const sockaddr *>(&addr),
             address_length(addr)) != 0)
    return detail::last_error();
  return {};
}

SAFE_CXX_VOUCHED inline std::expected<void, std::error_code>
connect(const unique_fd &fd, const sockaddr_storage &addr) {
  if (::connect(fd.get(), reinterpret_cast<const sockaddr *>(&addr),
                address_length(addr)) != 0)
    return detail::last_error();
  return {};
}

} // namespace safe
