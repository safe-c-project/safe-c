// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/9f26ce37f5be86ea11bfc6831366558650b1f6ff
// fix: CVE-2018-5805: throw when the image is larger than 640 by 480
#include <array>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

struct QuicktakeState {
  std::array<std::array<std::uint8_t, 644>, 484> pixel = {};
};

std::vector<int> quicktake_100_load_raw(std::size_t width, std::size_t height) {
  if (width > 640 || height > 480) throw std::runtime_error("corrupt file");
  auto state = std::make_unique<QuicktakeState>();
  for (auto &row : state->pixel) row.fill(0x80);
  for (std::size_t row = 2; row < height + 2; row++)
    for (std::size_t col = 2 + (row & 1); col < width + 2; col += 2) {
      int value = (state->pixel[row - 1][col - 1] + 2 * state->pixel[row - 1][col + 1] + state->pixel[row][col - 2]) >> 2;
      state->pixel[row][col] = static_cast<std::uint8_t>(value);
    }
  std::vector<int> raw;
  for (std::size_t row = 0; row < height; row++) raw.push_back(state->pixel[row + 2][2]);
  return raw;
}

int main() {
  try {
    std::printf("%zu\n", quicktake_100_load_raw(640, 700).size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
