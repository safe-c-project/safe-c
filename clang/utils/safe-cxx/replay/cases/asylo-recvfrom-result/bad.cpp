// project: Asylo
// ref: https://github.com/google/asylo/commit/6e158d558abd3c29a0208e30c97c9a8c5bd4230f
// cause: CVE-2020-8943: the result of the host's recvfrom is returned to a caller that uses it as the length of its buffer
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <span>
#include <stdexcept>
#include <vector>

struct HostDatagram {
  std::size_t result = 0;
  std::vector<std::uint8_t> payload;
};

std::size_t enclave_recvfrom(std::span<std::uint8_t> buffer, const HostDatagram &host) {
  const std::size_t count = std::min(buffer.size(), host.payload.size());
  for (std::size_t i = 0; i < count; i++) buffer[i] = host.payload[i];
  return host.result;
}

unsigned checksum(const HostDatagram &host) {
  std::vector<std::uint8_t> buffer(64);
  const std::size_t received = enclave_recvfrom(buffer, host);
  unsigned sum = 0;
  for (std::size_t i = 0; i < received; i++) sum += buffer[i];
  return sum;
}

int main() {
  HostDatagram datagram;
  datagram.payload.resize(10, 2);
  datagram.result = 10;
  std::printf("%u\n", checksum(datagram));
  datagram.result = 65;
  try {
    std::printf("%u\n", checksum(datagram));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
