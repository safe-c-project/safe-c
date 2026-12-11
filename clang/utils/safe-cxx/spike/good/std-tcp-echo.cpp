// A TCP echo over loopback with safe-cxx-std only: no descriptor number, no
// sockaddr, no pointer or length. The server binds port 0 and reads back the
// port the kernel picked; every descriptor is closed by its unique_fd.
// run:
#include <safe/address.hpp>
#include <safe/fd.hpp>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

int main() {
  safe::ignore_sigpipe();
  auto any = safe::address::parse("127.0.0.1", 0);
  if (!any)
    return 1;
  safe::unique_fd server = safe::socket(AF_INET, SOCK_STREAM).value();
  if (!safe::set_reuse_address(server, true) || !safe::bind(server, *any) ||
      !safe::listen(server, 1))
    return 2;
  auto where = safe::local_address(server);
  if (!where || where->port() == 0)
    return 3;

  safe::unique_fd client = safe::socket(AF_INET, SOCK_STREAM).value();
  if (!safe::connect(client, *where))
    return 4;
  auto accepted = safe::accept(server);
  if (!accepted || accepted->second.family() != AF_INET)
    return 5;
  safe::unique_fd conn = std::move(accepted->first);
  auto peer = safe::peer_address(conn);
  auto mine = safe::local_address(client);
  if (!peer || !mine || *peer != *mine)
    return 6;

  auto sent = safe::send(client, "ping");
  if (!sent || *sent != 4)
    return 7;
  std::vector<char> buf(16);
  auto got = safe::recv(conn, buf);
  if (!got || *got != 4)
    return 8;
  buf.resize(*got);
  auto echoed = safe::send(conn, buf);
  if (!echoed || *echoed != 4)
    return 9;
  std::string back(4, '\0');
  auto n = safe::recv(client, back);
  if (!n || *n != 4)
    return 10;
  std::printf("%s\n", back.c_str());
  return back == "ping" ? 0 : 11;
}
