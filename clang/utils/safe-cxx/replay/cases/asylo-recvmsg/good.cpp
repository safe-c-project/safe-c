// project: Asylo
// ref: https://github.com/google/asylo/commit/fa6485c5d16a7355eab047d4a44345a73bc9131e
// fix: CVE-2020-8940: compare the result with the total size of the buffers
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

struct HostReply {
  std::size_t result = 0;
  std::vector<std::uint8_t> data;
};

std::size_t recv_message(std::vector<std::vector<std::uint8_t>> &buffers, const HostReply &reply) {
  std::size_t total = 0;
  for (const std::vector<std::uint8_t> &b : buffers) total += b.size();
  if (reply.result > total || reply.result > reply.data.size()) throw std::runtime_error("result exceeds requested");
  std::size_t copied = 0;
  for (std::vector<std::uint8_t> &b : buffers) {
    const std::size_t count = std::min(b.size(), reply.result - copied);
    for (std::size_t i = 0; i < count; i++) b[i] = reply.data[copied + i];
    copied += count;
  }
  return copied;
}

int main() {
  std::vector<std::vector<std::uint8_t>> buffers(3, std::vector<std::uint8_t>(32));
  HostReply reply;
  reply.data.resize(40, 1);
  reply.result = 40;
  std::printf("%zu\n", recv_message(buffers, reply));
  reply.result = 4000; // the host claims more than it sent
  try {
    std::printf("%zu\n", recv_message(buffers, reply));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
