// project: LibreOffice
// ref: https://github.com/LibreOffice/core/commit/65dcd1d8195069c8c8acb3a188b8e5616c51029c
// cause: CVE-2017-7882: the data of an earlier background tag is not cleared, so the space left for the new block is computed as a negative number
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

constexpr int kBlock = 65535;

struct BackInfo {
  int size = 0;
  std::vector<std::uint8_t> data;
};

std::size_t read_block(std::span<std::uint8_t> out) {
  for (std::uint8_t &b : out) b = 0x42;
  return out.size();
}

void read_background_tag(BackInfo &info, int size) {
  info.size = size;
  for (int i = 0; i < info.size; i += kBlock) {
    const int old_size = static_cast<int>(info.data.size());
    const int block = std::min(kBlock, info.size - old_size);
    info.data.resize(static_cast<std::size_t>(old_size + block));
    const std::size_t begin = static_cast<std::size_t>(old_size);
    read_block(std::span<std::uint8_t>(info.data).subspan(begin, static_cast<std::size_t>(block)));
  }
  info.size = static_cast<int>(info.data.size());
}

int main() {
  BackInfo info;
  read_background_tag(info, 400);
  read_background_tag(info, 100);
  std::printf("%d\n", info.size);
}
