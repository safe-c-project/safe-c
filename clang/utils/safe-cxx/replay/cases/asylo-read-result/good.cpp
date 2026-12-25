// project: Asylo
// ref: https://github.com/google/asylo/commit/b1d120a2c7d7446d2cc58d517e20a1b184b82200
// fix: CVE-2020-8942: check that the number is not larger than the request
#include <cstdint>
#include <cstdio>
#include <span>
#include <stdexcept>
#include <vector>

struct Host {
  long lie = 0;
  long read(std::span<std::uint8_t> buffer) const {
    for (std::uint8_t &b : buffer) b = 'r';
    return lie != 0 ? lie : static_cast<long>(buffer.size());
  }
};

long enclave_read(const Host &host, std::span<std::uint8_t> buffer) {
  const long result = host.read(buffer);
  if (result != -1 && result > static_cast<long>(buffer.size())) throw std::runtime_error("read result exceeds requested");
  return result;
}

std::vector<std::uint8_t> read_some(const Host &host) {
  std::vector<std::uint8_t> buffer(32), out;
  const long count = enclave_read(host, buffer);
  for (long i = 0; i < count; i++) out.push_back(buffer[static_cast<std::size_t>(i)]);
  return out;
}

int main() {
  Host honest;
  std::printf("%zu\n", read_some(honest).size());
  Host hostile;
  hostile.lie = 100;
  try {
    std::printf("%zu\n", read_some(hostile).size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
