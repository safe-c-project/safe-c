// project: GameNetworkingSockets
// ref: https://github.com/ValveSoftware/GameNetworkingSockets/commit/e0c86dcb9139771db3db0cfdb1fb8bef0af19c43
// cause: CVE-2020-6016: a segment with a negative offset is stored, and the message is put together before the start of its buffer
#include <cstdint>
#include <cstdio>
#include <map>
#include <vector>

constexpr int kMaxMessage = 20 * 1200;

struct Segment {
  std::vector<std::uint8_t> data;
  bool last = false;
};

struct Receiver {
  std::map<int, Segment> segments; // by offset

  std::size_t receive(int offset, const Segment &segment) {
    segments[offset] = segment;
    int size = -1;
    for (const auto &entry : segments)
      if (entry.second.last) size = entry.first + static_cast<int>(entry.second.data.size());
    if (size <= 0 || size > kMaxMessage) return 0;
    std::vector<std::uint8_t> message(static_cast<std::size_t>(size));
    for (const auto &entry : segments) {
      std::size_t at = static_cast<std::size_t>(entry.first);
      for (std::uint8_t b : entry.second.data) message[at++] = b;
    }
    return message.size();
  }
};

int main() {
  Receiver receiver;
  Segment first;
  first.data.resize(16, 1);
  receiver.receive(-12, first);
  Segment last;
  last.data.resize(16, 2);
  last.last = true;
  std::printf("%zu\n", receiver.receive(16, last));
}
