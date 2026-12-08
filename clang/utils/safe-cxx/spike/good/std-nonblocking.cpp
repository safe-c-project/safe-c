// A nonblocking recv with nothing to read is an error_code
// (resource_unavailable_try_again, EAGAIN), not -1 and errno; a receive
// timeout fails the same way.
// run:
#include <safe/address.hpp>
#include <safe/fd.hpp>
#include <chrono>
#include <string>
#include <system_error>
#include <utility>

int main() {
  using namespace std::chrono_literals;
  safe::unique_fd server = safe::socket(AF_INET, SOCK_STREAM).value();
  if (!safe::bind(server, safe::address::parse("127.0.0.1", 0).value()) ||
      !safe::listen(server))
    return 1;
  safe::unique_fd client = safe::socket(AF_INET, SOCK_STREAM).value();
  if (!safe::connect(client, safe::local_address(server).value()))
    return 2;
  safe::unique_fd conn = std::move(safe::accept(server).value().first);

  if (!safe::set_nonblocking(conn, true))
    return 3;
  std::string buf(8, '\0');
  auto r = safe::recv(conn, buf);
  if (r || r.error() != std::errc::resource_unavailable_try_again)
    return 4;

  if (!safe::set_nonblocking(conn, false) ||
      !safe::set_timeout(conn, 20ms, 0ms))
    return 5;
  auto t = safe::recv(conn, buf);
  if (t || t.error() != std::errc::resource_unavailable_try_again)
    return 6;

  if (!safe::write(client, std::string("hi")))
    return 7;
  auto n = safe::read(conn, buf);
  if (!n || *n != 2 || buf.substr(0, 2) != "hi")
    return 8;
  return 0;
}
