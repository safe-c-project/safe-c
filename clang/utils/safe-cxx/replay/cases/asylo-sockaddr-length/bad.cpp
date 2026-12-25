// project: Asylo
// ref: https://github.com/google/asylo/commit/bda9772e7872b0d2b9bee32930cf7a4983837b39
// cause: CVE-2020-8938: a socket address from the host is converted without comparing its length with the address family
#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

constexpr unsigned kInet = 2;
constexpr unsigned kInet6 = 10;

struct SockAddr {
  unsigned family = 0;
  unsigned port = 0;
  std::array<std::uint8_t, 16> address = {};
};

bool from_klinux_sock_addr(std::span<const std::uint8_t> input, SockAddr &output) {
  if (input.size() < 2) return false;
  output.family = input[0];
  const std::size_t address_size = output.family == kInet6 ? 16 : 4;
  const std::size_t address_at = output.family == kInet6 ? 8 : 4;
  if (output.family != kInet && output.family != kInet6) return false;
  output.port = static_cast<unsigned>(input[2]) << 8 | input[3];
  for (std::size_t i = 0; i < address_size; i++) output.address[i] = input[address_at + i];
  return true;
}

int main() {
  std::vector<std::uint8_t> reply = {2, 0, 0, 80, 127, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0};
  SockAddr address;
  std::printf("%d\n", from_klinux_sock_addr(reply, address));
  reply[0] = 10; // the host says IPv6 and sends 16 bytes
  std::printf("%d\n", from_klinux_sock_addr(reply, address));
}
