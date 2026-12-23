// safe::unique_fd: a file descriptor with one owner, closed once, and the
// socket and descriptor calls on it. POSIX only.
//
// A descriptor is an int anyone may copy, and close(int) on one copy leaves
// the others naming whatever open() or accept() reuses the number for next.
// Safe C++ refuses close(int) in checked code; a unique_fd closes its
// descriptor in its destructor, and the factories below are the only way to
// make one, so no two unique_fds share a number. The calls below take the
// unique_fd, a buffer by reference and a safe::address, so checked code needs
// no raw pointer, length or descriptor number.
#pragma once
#include "config.hpp"
#include "address.hpp"
#include "result.hpp"

#if __has_include(<sys/socket.h>)
#include <array>
#include <cerrno>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
#if __cplusplus >= 202002L
#include <span>
#endif

#include <csignal>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

namespace safe {

class unique_fd;
class pollfd_entry;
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

  // The number, for a C call no wrapper below covers, such as shutdown.
  // A reference, so that the borrow checker ties it to this
  // object; the number copied out of it is just a number, and closing it is
  // refused.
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

inline result<unique_fd> adopt_or_error(int fd) {
  if (fd < 0)
    return last_error();
  return fd_access::adopt(fd);
}
inline result<void> ok_or_error(int rc) {
  if (rc != 0)
    return last_error();
  return {};
}

inline result<std::size_t> send_bytes(int fd, const char *p, std::size_t n) {
  // Linux raises SIGPIPE on a closed peer unless told not to; macOS has no
  // MSG_NOSIGNAL (see ignore_sigpipe).
#ifdef MSG_NOSIGNAL
  const int flags = MSG_NOSIGNAL;
#else
  const int flags = 0;
#endif
  for (;;) {
    ssize_t r = ::send(fd, p, n, flags);
    if (r >= 0)
      return static_cast<std::size_t>(r);
    if (errno != EINTR)
      return last_error();
  }
}
inline result<std::size_t> recv_bytes(int fd, char *p, std::size_t n) {
  for (;;) {
    ssize_t r = ::recv(fd, p, n, 0);
    if (r >= 0)
      return static_cast<std::size_t>(r);
    if (errno != EINTR)
      return last_error();
  }
}
inline result<std::size_t> write_bytes(int fd, const char *p, std::size_t n) {
  for (;;) {
    ssize_t r = ::write(fd, p, n);
    if (r >= 0)
      return static_cast<std::size_t>(r);
    if (errno != EINTR)
      return last_error();
  }
}
inline result<std::size_t> read_bytes(int fd, char *p, std::size_t n) {
  for (;;) {
    ssize_t r = ::read(fd, p, n);
    if (r >= 0)
      return static_cast<std::size_t>(r);
    if (errno != EINTR)
      return last_error();
  }
}

inline timeval to_timeval(std::chrono::milliseconds ms) {
  if (ms.count() < 0)
    ms = std::chrono::milliseconds(0);
  timeval tv{};
  tv.tv_sec = static_cast<decltype(tv.tv_sec)>(ms.count() / 1000);
  tv.tv_usec = static_cast<decltype(tv.tv_usec)>((ms.count() % 1000) * 1000);
  return tv;
}

inline result<address> sockname(int fd, bool peer) {
  sockaddr_storage ss{};
  socklen_t len = sizeof ss;
  auto *sa = reinterpret_cast<sockaddr *>(&ss);
  if ((peer ? ::getpeername(fd, sa, &len) : ::getsockname(fd, sa, &len)) != 0)
    return last_error();
  return address_access::from(ss, len);
}

result<int> poll_entries(const pollfd_entry *entries, std::size_t n,
                         std::chrono::milliseconds timeout, short *revents);
} // namespace detail

// Making descriptors. Each returns the error from errno on failure.

SAFE_CXX_VOUCHED inline result<unique_fd> socket(int domain, int type,
                                                 int protocol = 0) {
  return detail::adopt_or_error(::socket(domain, type, protocol));
}

SAFE_CXX_VOUCHED inline result<unique_fd>
open(const std::string &path, int flags, mode_t mode = 0) {
  return detail::adopt_or_error(::open(path.c_str(), flags, mode));
}

// The new connection and the peer's address.
SAFE_CXX_VOUCHED inline result<std::pair<unique_fd, address>>
accept(const unique_fd &listener) {
  sockaddr_storage ss{};
  for (;;) {
    socklen_t len = sizeof ss;
    int fd = ::accept(listener.get(), reinterpret_cast<sockaddr *>(&ss), &len);
    if (fd >= 0)
      return std::pair<unique_fd, address>(detail::fd_access::adopt(fd),
                                           detail::address_access::from(ss, len));
    if (errno != EINTR)
      return detail::last_error();
  }
}

// Socket set-up.

SAFE_CXX_VOUCHED inline result<void> bind(const unique_fd &fd,
                                          const address &addr) {
  return detail::ok_or_error(::bind(fd.get(), detail::address_access::ptr(addr),
                                    detail::address_access::len(addr)));
}

SAFE_CXX_VOUCHED inline result<void> connect(const unique_fd &fd,
                                             const address &addr) {
  return detail::ok_or_error(::connect(fd.get(),
                                       detail::address_access::ptr(addr),
                                       detail::address_access::len(addr)));
}

SAFE_CXX_VOUCHED inline result<void> listen(const unique_fd &fd,
                                            int backlog = SOMAXCONN) {
  return detail::ok_or_error(::listen(fd.get(), backlog));
}

// The address the peer of a connected socket has, and the one this end is
// bound to (the port the kernel picked after binding port 0).
SAFE_CXX_VOUCHED inline result<address> peer_address(const unique_fd &fd) {
  return detail::sockname(fd.get(), true);
}
SAFE_CXX_VOUCHED inline result<address> local_address(const unique_fd &fd) {
  return detail::sockname(fd.get(), false);
}

SAFE_CXX_VOUCHED inline result<void> set_nonblocking(const unique_fd &fd,
                                                     bool on) {
  int flags = ::fcntl(fd.get(), F_GETFL);
  if (flags < 0)
    return detail::last_error();
  flags = on ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK);
  return detail::ok_or_error(::fcntl(fd.get(), F_SETFL, flags));
}

// SO_RCVTIMEO and SO_SNDTIMEO; zero means wait forever. A timed-out call
// fails with resource_unavailable_try_again.
SAFE_CXX_VOUCHED inline result<void>
set_timeout(const unique_fd &fd, std::chrono::milliseconds recv,
            std::chrono::milliseconds send) {
  timeval r = detail::to_timeval(recv), s = detail::to_timeval(send);
  if (::setsockopt(fd.get(), SOL_SOCKET, SO_RCVTIMEO, &r, sizeof r) != 0)
    return detail::last_error();
  return detail::ok_or_error(
      ::setsockopt(fd.get(), SOL_SOCKET, SO_SNDTIMEO, &s, sizeof s));
}

// SO_REUSEADDR: a restarted server may bind its port while old connections
// to it linger in TIME_WAIT.
SAFE_CXX_VOUCHED inline result<void> set_reuse_address(const unique_fd &fd,
                                                       bool on) {
  int v = on ? 1 : 0;
  return detail::ok_or_error(
      ::setsockopt(fd.get(), SOL_SOCKET, SO_REUSEADDR, &v, sizeof v));
}

// SO_ERROR: the error a nonblocking connect finished with, once poll says
// the socket is writable. Reading it clears it.
SAFE_CXX_VOUCHED inline result<void> socket_error(const unique_fd &fd) {
  int err = 0;
  socklen_t len = sizeof err;
  if (::getsockopt(fd.get(), SOL_SOCKET, SO_ERROR, &err, &len) != 0)
    return detail::last_error();
  if (err != 0)
    return fail(std::error_code(err, std::system_category()));
  return {};
}

// A write to a socket whose peer has gone raises SIGPIPE, which kills the
// process; after this the write fails with broken_pipe instead. safe::send
// already avoids it on Linux; macOS and safe::write need this.
SAFE_CXX_VOUCHED inline void ignore_sigpipe() { ::signal(SIGPIPE, SIG_IGN); }

// Byte I/O. Each returns how many bytes moved (0 from recv or read is end of
// stream) and retries on EINTR. A nonblocking descriptor with nothing to do
// fails with resource_unavailable_try_again (EAGAIN).

SAFE_CXX_VOUCHED inline result<std::size_t> send(const unique_fd &fd,
                                                 std::string_view s) {
  return detail::send_bytes(fd.get(), s.data(), s.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> send(const unique_fd &fd,
                                                 const std::string &s) {
  return detail::send_bytes(fd.get(), s.data(), s.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> send(const unique_fd &fd,
                                                 const std::vector<char> &b) {
  return detail::send_bytes(fd.get(), b.data(), b.size());
}
namespace detail {
// The text of a string literal, or a whole array that has no NUL.
template <std::size_t N>
SAFE_CXX_VOUCHED std::string_view array_text(const char (&s)[N]) {
  const void *end = std::memchr(s, 0, N);
  return std::string_view(
      s, end ? static_cast<std::size_t>(static_cast<const char *>(end) - s)
             : N);
}
} // namespace detail
// A string literal: its text, without the terminating NUL.
template <std::size_t N>
SAFE_CXX_VOUCHED result<std::size_t> send(const unique_fd &fd,
                                          const char (&s)[N]) {
  return send(fd, detail::array_text(s));
}

SAFE_CXX_VOUCHED inline result<std::size_t> write(const unique_fd &fd,
                                                  std::string_view s) {
  return detail::write_bytes(fd.get(), s.data(), s.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> write(const unique_fd &fd,
                                                  const std::string &s) {
  return detail::write_bytes(fd.get(), s.data(), s.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> write(const unique_fd &fd,
                                                  const std::vector<char> &b) {
  return detail::write_bytes(fd.get(), b.data(), b.size());
}
template <std::size_t N>
SAFE_CXX_VOUCHED result<std::size_t> write(const unique_fd &fd,
                                           const char (&s)[N]) {
  return write(fd, detail::array_text(s));
}

// Into the buffer's current size; it is not resized.
SAFE_CXX_VOUCHED inline result<std::size_t> recv(const unique_fd &fd,
                                                 std::string &b) {
  return detail::recv_bytes(fd.get(), b.data(), b.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> recv(const unique_fd &fd,
                                                 std::vector<char> &b) {
  return detail::recv_bytes(fd.get(), b.data(), b.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> read(const unique_fd &fd,
                                                 std::string &b) {
  return detail::read_bytes(fd.get(), b.data(), b.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> read(const unique_fd &fd,
                                                 std::vector<char> &b) {
  return detail::read_bytes(fd.get(), b.data(), b.size());
}

#if __cplusplus >= 202002L
SAFE_CXX_VOUCHED inline result<std::size_t> send(const unique_fd &fd,
                                                 std::span<const char> b) {
  return detail::send_bytes(fd.get(), b.data(), b.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> write(const unique_fd &fd,
                                                  std::span<const char> b) {
  return detail::write_bytes(fd.get(), b.data(), b.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> recv(const unique_fd &fd,
                                                 std::span<char> b) {
  return detail::recv_bytes(fd.get(), b.data(), b.size());
}
SAFE_CXX_VOUCHED inline result<std::size_t> read(const unique_fd &fd,
                                                 std::span<char> b) {
  return detail::read_bytes(fd.get(), b.data(), b.size());
}
#endif

// One descriptor for safe::poll and the events to wait for. Made only from a
// unique_fd, which it borrows: it holds the number, and the borrow keeps the
// unique_fd (so the number) alive and unmoved while the entry exists.
// safe::poll takes the entries by const reference and returns what happened
// to each: a container of borrowing entries may not be passed to be changed.
class SAFE_CXX_VOUCHED pollfd_entry {
public:
  pollfd_entry(const unique_fd &fd SAFE_CXX_LIFETIMEBOUND, short events)
      : fd_(fd.get()), events_(events) {}
  short events() const { return events_; }

private:
  friend result<int> detail::poll_entries(const pollfd_entry *, std::size_t,
                                          std::chrono::milliseconds, short *);
  int fd_;
  short events_;
};

namespace detail {
inline result<int> poll_entries(const pollfd_entry *entries, std::size_t n,
                                std::chrono::milliseconds timeout,
                                short *revents) {
  std::vector<pollfd> fds(n);
  for (std::size_t i = 0; i < n; ++i)
    fds[i] = pollfd{entries[i].fd_, entries[i].events_, 0};
  long long ms = timeout.count();
  int t = ms < 0 ? -1 : ms > INT_MAX ? INT_MAX : static_cast<int>(ms);
  int rc = ::poll(fds.data(), static_cast<nfds_t>(n), t);
  if (rc < 0)
    return last_error();
  for (std::size_t i = 0; i < n; ++i)
    revents[i] = fds[i].revents;
  return rc;
}
} // namespace detail

// Waits until an entry is ready or the timeout passes (a negative timeout
// waits forever). Returns each entry's revents in the same order, all zero
// on a timeout.
SAFE_CXX_VOUCHED inline result<std::vector<short>>
poll(const std::vector<pollfd_entry> &fds, std::chrono::milliseconds timeout) {
  std::vector<short> revents(fds.size());
  auto rc = detail::poll_entries(fds.data(), fds.size(), timeout,
                                 revents.data());
  if (!rc)
    return fail(rc.error());
  return revents;
}
template <std::size_t N>
SAFE_CXX_VOUCHED result<std::array<short, N>>
poll(const std::array<pollfd_entry, N> &fds,
     std::chrono::milliseconds timeout) {
  std::array<short, N> revents{};
  auto rc = detail::poll_entries(fds.data(), N, timeout, revents.data());
  if (!rc)
    return fail(rc.error());
  return revents;
}
#if __cplusplus >= 202002L
SAFE_CXX_VOUCHED inline result<std::vector<short>>
poll(std::span<const pollfd_entry> fds, std::chrono::milliseconds timeout) {
  std::vector<short> revents(fds.size());
  auto rc = detail::poll_entries(fds.data(), fds.size(), timeout,
                                 revents.data());
  if (!rc)
    return fail(rc.error());
  return revents;
}
#endif

} // namespace safe
#endif
