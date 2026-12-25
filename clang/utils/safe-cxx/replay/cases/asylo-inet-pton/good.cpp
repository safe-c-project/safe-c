// project: Asylo
// ref: https://github.com/google/asylo/commit/8fed5e334131abaf9c5e17307642fbf6ce4a57ec
// fix: CVE-2020-8941: check the size
#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <stdexcept>
#include <vector>

using HostCall = std::vector<std::uint8_t>;

struct Address {
  std::array<std::uint8_t, 16> bytes = {};
  std::size_t size = 0;
};

Address inet_pton(bool ipv6, std::span<const std::uint8_t> host_buffer) {
  Address address;
  address.size = ipv6 ? 16 : 4;
  if (host_buffer.size() != address.size) throw std::runtime_error("inet_pton: unexpected output size");
  for (std::size_t i = 0; i < address.size; i++) address.bytes[i] = host_buffer[i];
  return address;
}

int main() {
  const HostCall good = {127, 0, 0, 1};
  std::printf("%d\n", inet_pton(false, good).bytes[0]);
  const HostCall crafted = {0xfe, 0x80};
  try {
    std::printf("%d\n", inet_pton(true, crafted).bytes[0]);
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
