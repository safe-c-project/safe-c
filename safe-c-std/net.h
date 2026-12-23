/* TCP sockets, IPv4 and IPv6. The socket API passes every address as a cast
   'struct sockaddr *', which Safe C refuses, so those calls (and inet_pton,
   which nothing says the size of) are in small '__unsafe' functions here,
   once; recv and send are checked against their sizes like any libc call.

     int s = net_listen("0.0.0.0", 8080);   every IPv4 address; "::" for IPv6,
                                            "127.0.0.1" or "::1" for this machine
     int c = net_accept(s);                 the next connection, or -1
     long n = net_recv(c, buf, sizeof buf); checked: at most sizeof buf
     net_send(c, "hello", 5);               all of it, or -1
     net_close(c);
     int k = net_connect("127.0.0.1", 8080);

   Addresses are numbers (an IPv4 or IPv6 literal), not host names.
   Under systemd socket activation, net_systemd() is the socket it passed. */
#ifndef SAFEC_NET_H
#define SAFEC_NET_H
#include "safec.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#if defined(__clang__)
#pragma clang assume_nonnull begin
#endif

/* An address and its length, for whichever family it is. */
struct _Private net_addr_ {
  struct sockaddr_storage a;
  socklen_t len;
};

/* The socket API takes each address as a 'struct sockaddr *': these casts,
   and inet_pton, are the only unchecked code here. */
__unsafe static inline int net_parse_(const char *__null_terminated host, int port,
                                      struct net_addr_ *out) {
  memset(out, 0, sizeof *out);
  struct sockaddr_in *v4 = (struct sockaddr_in *)&out->a;
  if (inet_pton(AF_INET, host, &v4->sin_addr) == 1) {
    v4->sin_family = AF_INET;
    v4->sin_port = htons((unsigned short)port);
    out->len = sizeof *v4;
    return 0;
  }
  struct sockaddr_in6 *v6 = (struct sockaddr_in6 *)&out->a;
  if (inet_pton(AF_INET6, host, &v6->sin6_addr) == 1) {
    v6->sin6_family = AF_INET6;
    v6->sin6_port = htons((unsigned short)port);
    out->len = sizeof *v6;
    return 0;
  }
  return -1;
}
__unsafe static inline int net_family_(const struct net_addr_ *a) {
  return a->a.ss_family;
}
__unsafe static inline int net_bind_(int s, const struct net_addr_ *a) {
  int one = 1;
  return setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one) == 0 &&
                 bind(s, (const struct sockaddr *)&a->a, a->len) == 0
             ? 0
             : -1;
}
__unsafe static inline int net_connect_(int s, const struct net_addr_ *a) {
  return connect(s, (const struct sockaddr *)&a->a, a->len);
}
__unsafe static inline int net_port_(int s) {
  struct sockaddr_storage a;
  memset(&a, 0, sizeof a);
  socklen_t n = sizeof a;
  if (getsockname(s, (struct sockaddr *)&a, &n) != 0)
    return -1;
  if (a.ss_family == AF_INET)
    return ntohs(((struct sockaddr_in *)&a)->sin_port);
  if (a.ss_family == AF_INET6)
    return ntohs(((struct sockaddr_in6 *)&a)->sin6_port);
  return -1;
}

/* A socket listening on host:port (port 0: any free one), or -1. */
static inline int net_listen(const char *__null_terminated host, int port) {
  struct net_addr_ a;
  if (net_parse_(host, port, &a) != 0)
    return -1;
  int s = socket(net_family_(&a), SOCK_STREAM, 0);
  if (s < 0)
    return -1;
  if (net_bind_(s, &a) != 0 || listen(s, 128) != 0) {
    close(s);
    return -1;
  }
  return s;
}

/* The port a socket is bound to, or -1. */
static inline int net_port(int s) { return net_port_(s); }

/* A connection to host:port, or -1. */
static inline int net_connect(const char *__null_terminated host, int port) {
  struct net_addr_ a;
  if (net_parse_(host, port, &a) != 0)
    return -1;
  int s = socket(net_family_(&a), SOCK_STREAM, 0);
  if (s < 0)
    return -1;
  if (net_connect_(s, &a) != 0) {
    close(s);
    return -1;
  }
  return s;
}

/* The socket systemd passed (LISTEN_FDS, for this process), or -1. */
static inline int net_systemd(void) {
  const char *_Nullable pid = getenv("LISTEN_PID");
  if (!pid || strtol(pid, NULL, 10) != (long)getpid())
    return -1;
  const char *_Nullable fds = getenv("LISTEN_FDS");
  return fds && strtol(fds, NULL, 10) >= 1 ? 3 : -1;
}

/* The next connection on s, or -1 (errno says why). */
static inline int net_accept(int s) { return accept(s, NULL, NULL); }

/* Up to n bytes into buf: how many, 0 at the end of the stream, or -1. */
static inline long net_recv(int fd, char *__counted_by(n) buf, size_t n) {
  return (long)recv(fd, buf, n, 0);
}

/* All n bytes of buf: 0, or -1. */
static inline int net_send(int fd, const char *__counted_by(n) buf, size_t n) {
  size_t done = 0;
  while (done < n) {
    long k = (long)send(fd, buf + done, n - done, 0);
    if (k <= 0)
      return -1;
    done += (size_t)k;
  }
  return 0;
}

static inline void net_close(int fd) { close(fd); }

#if defined(__clang__)
#pragma clang assume_nonnull end
#endif
#endif
