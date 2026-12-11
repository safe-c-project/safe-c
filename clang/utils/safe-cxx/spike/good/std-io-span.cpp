// From C++20 the byte calls also take a std::span, so a std::array or part
// of a buffer works without a copy.
// flags: -std=c++20
// run:
#include <safe/address.hpp>
#include <safe/fd.hpp>
#include <array>
#include <span>
#include <utility>

int main() {
  safe::unique_fd server = safe::socket(AF_INET6, SOCK_STREAM).value();
  if (!safe::bind(server, safe::address::parse("::1", 0).value()) ||
      !safe::listen(server))
    return 1;
  safe::unique_fd client = safe::socket(AF_INET6, SOCK_STREAM).value();
  if (!safe::connect(client, safe::local_address(server).value()))
    return 2;
  safe::unique_fd conn = std::move(safe::accept(server).value().first);

  std::array<char, 6> out{'h', 'e', 'l', 'l', 'o', '!'};
  auto sent = safe::send(client, std::span<const char>(out).first(5));
  if (!sent || *sent != 5)
    return 3;
  std::array<char, 8> in{};
  auto got = safe::recv(conn, std::span<char>(in));
  if (!got || *got != 5 || in[0] != 'h' || in[4] != 'o')
    return 4;
  return 0;
}
