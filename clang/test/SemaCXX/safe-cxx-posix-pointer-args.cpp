// POSIX I/O calls take no raw pointer in Safe C++, not even the data(),
// size() or &obj, sizeof obj shapes; the error names the safe-cxx-std call to
// use instead.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify %t/use.cpp

//--- sys/posix.h
#pragma once
typedef unsigned long size_t;
typedef long ssize_t;
typedef unsigned socklen_t;
struct sockaddr { unsigned short sa_family; };
struct in_addr { unsigned s_addr; };
struct sockaddr_in { unsigned short sin_family; unsigned short sin_port; in_addr sin_addr; };
struct pollfd { int fd; short events; short revents; };
extern "C" {
ssize_t send(int, const void *, size_t, int);
ssize_t recv(int, void *, size_t, int);
ssize_t read(int, void *, size_t);
ssize_t write(int, const void *, size_t);
int setsockopt(int, int, int, const void *, socklen_t);
int getsockopt(int, int, int, void *, socklen_t *);
int bind(int, const sockaddr *, socklen_t);
int accept(int, sockaddr *, socklen_t *);
int inet_pton(int, const char *, void *);
const char *inet_ntop(int, const void *, char *, socklen_t);
int poll(pollfd *, unsigned, int);
}

//--- use.cpp
#include <posix.h>

void f(int fd, char (&buf)[16], pollfd (&fds)[1]) {
  send(fd, buf, sizeof buf, 0); // expected-error {{raw pointer passed to 'send' is not allowed in Safe C++; use safe::send from <safe/fd.hpp> instead}}
  recv(fd, buf, sizeof buf, 0); // expected-error {{use safe::recv from <safe/fd.hpp> instead}}
  read(fd, buf, sizeof buf); // expected-error {{use safe::read from <safe/fd.hpp> instead}}
  write(fd, buf, sizeof buf); // expected-error {{use safe::write from <safe/fd.hpp> instead}}
  poll(fds, 1, 0); // expected-error {{use safe::poll with safe::pollfd_entry from <safe/fd.hpp> instead}}
}

void g(int fd) {
  int one = 1;
  // expected-error@+2 {{use safe::set_reuse_address or safe::set_timeout from <safe/fd.hpp> instead}}
  // expected-error@+1 {{taking the address of an object is not allowed in Safe C++}}
  setsockopt(fd, 1, 4, &one, sizeof one);
  int err = 0;
  socklen_t len = sizeof err;
  // expected-error@+4 {{use safe::socket_error (SO_ERROR) from <safe/fd.hpp> instead}}
  // expected-error@+3 {{use safe::socket_error (SO_ERROR) from <safe/fd.hpp> instead}}
  // expected-error@+2 {{taking the address of an object is not allowed in Safe C++}}
  // expected-error@+1 {{taking the address of an object is not allowed in Safe C++}}
  getsockopt(fd, 1, 4103, &err, &len);
  sockaddr_in addr{};
  // expected-error@+3 {{use safe::bind with a safe::address from <safe/fd.hpp> instead}}
  // expected-error@+2 {{reinterpret_cast is not allowed in Safe C++}}
  // expected-error@+1 {{taking the address of an object is not allowed in Safe C++}}
  bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof addr);
  // expected-error@+2 {{use safe::address::parse from <safe/address.hpp> instead}}
  // expected-error@+1 {{taking the address of an object is not allowed in Safe C++}}
  inet_pton(2, "127.0.0.1", &addr.sin_addr);
  accept(fd, nullptr, nullptr);
}
