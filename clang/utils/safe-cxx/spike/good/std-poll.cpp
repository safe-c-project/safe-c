// safe::poll (safe-cxx-std) over loopback: a timeout with nothing to read,
// then a readable entry once the peer sends. The entries borrow their
// unique_fds; poll returns each one's revents. No descriptor number appears.
// run:
#include <safe/address.hpp>
#include <safe/fd.hpp>
#include <array>
#include <chrono>
#include <utility>
#include <vector>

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

  std::array<safe::pollfd_entry, 1> fds{safe::pollfd_entry(conn, POLLIN)};
  auto quiet = safe::poll(fds, 20ms);
  if (!quiet || (*quiet)[0] != 0)
    return 3;

  if (!safe::send(client, "x"))
    return 4;
  std::vector<safe::pollfd_entry> both;
  both.push_back(safe::pollfd_entry(client, POLLIN));
  both.push_back(safe::pollfd_entry(conn, POLLIN));
  auto ready = safe::poll(both, 1000ms);
  if (!ready || ready->size() != 2 || (*ready)[0] != 0 ||
      !((*ready)[1] & POLLIN))
    return 5;
  return 0;
}
