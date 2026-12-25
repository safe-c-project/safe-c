// project: GameNetworkingSockets
// ref: https://github.com/ValveSoftware/GameNetworkingSockets/commit/e0c86dcb9139771db3db0cfdb1fb8bef0af19c43
// fix: CVE-2020-6017: ignore a segment that is too long
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <span>
#include <vector>

constexpr std::size_t kMaxSegment = 1248;

struct SegmentData {
  std::array<std::uint8_t, kMaxSegment> buf = {};
  std::size_t size = 0;
};

struct UnreliableReceiver {
  std::vector<std::unique_ptr<const SegmentData>> segments;

  bool receive(std::span<const std::uint8_t> payload) {
    if (payload.size() > kMaxSegment) return false;
    SegmentData segment;
    segment.size = payload.size();
    for (std::size_t i = 0; i < payload.size(); i++) segment.buf[i] = payload[i];
    segments.push_back(std::make_unique<const SegmentData>(segment));
    return true;
  }
};

int main() {
  UnreliableReceiver receiver;
  std::vector<std::uint8_t> packet(1200, 3);
  receiver.receive(packet);
  std::vector<std::uint8_t> crafted(1500, 4); // only possible without encryption
  receiver.receive(crafted);
  std::printf("%zu\n", receiver.segments.size());
}
