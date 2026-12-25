// project: tcpflow
// ref: https://github.com/simsong/tcpflow/commit/a4e1cd14eb5ccc51ed271b65b3420f7d692c40eb
// cause: CVE-2018-14938: the 144 byte header length is subtracted from a shorter capture length and wraps
#include <cstdint>
#include <cstdio>
#include <vector>

constexpr std::size_t kPrismHeader = 144;

struct WifiParser {
  int beacons = 0;
  std::vector<std::uint8_t> packet;

  void handle_80211(std::size_t offset, std::size_t length) {
    if (length < 24) return;
    const unsigned control = packet[offset] | static_cast<unsigned>(packet[offset + 1]) << 8;
    if ((control >> 4 & 15) == 8) beacons++;
  }

  void handle_prism() {
    handle_80211(kPrismHeader, packet.size() - kPrismHeader);
  }
};

int main() {
  WifiParser parser;
  parser.packet.resize(200, 0);
  parser.packet[144] = 0x80;
  parser.handle_prism();
  WifiParser truncated;
  truncated.packet.resize(100, 0);
  truncated.handle_prism();
  std::printf("%d %d\n", parser.beacons, truncated.beacons);
}
