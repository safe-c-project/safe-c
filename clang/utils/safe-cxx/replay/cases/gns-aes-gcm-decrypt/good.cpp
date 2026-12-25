// project: GameNetworkingSockets
// ref: https://github.com/ValveSoftware/GameNetworkingSockets/commit/bea84e2844b647532a9b7fbc3a6a8989d66e49e3
// fix: CVE-2020-6018: fail when the buffer is too small
#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

constexpr std::size_t kTag = 16;

struct DecryptContext {
  std::uint8_t key = 0x5a;

  bool decrypt(std::span<const std::uint8_t> encrypted, std::span<std::uint8_t> plain, std::size_t &written) const {
    written = 0;
    if (encrypted.size() < kTag) return false;
    if (encrypted.size() > plain.size() + kTag) return false;
    const std::size_t length = encrypted.size() - kTag;
    for (std::size_t i = 0; i < length; i++) plain[i] = encrypted[i] ^ key;
    written = length;
    return true;
  }
};

bool process_packet(const std::vector<std::uint8_t> &packet) {
  const DecryptContext context;
  std::array<std::uint8_t, 512> plain = {};
  std::size_t written = 0;
  if (!context.decrypt(packet, plain, written)) return false;
  return written > 0 && plain[0] != 0;
}

int main() {
  std::printf("%d\n", process_packet(std::vector<std::uint8_t>(300, 1)));
  std::printf("%d\n", process_packet(std::vector<std::uint8_t>(900, 1)));
}
