// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/9f26ce37f5be86ea11bfc6831366558650b1f6ff
// cause: CVE-2018-5805: the decoder keeps a 484 by 644 pixel array and the file asks for more columns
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
