// project: OpenCV
// ref: https://github.com/opencv/opencv/pull/15531
// cause: CVE-2019-16249: the first row is loaded as 16 pixels of a patch that is 8 pixels wide with one row and column of border
#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

constexpr std::size_t kPatch = 8;

using Vec16 = std::array<std::uint8_t, 16>;

Vec16 load(std::span<const std::uint8_t> row, std::size_t lanes) {
  Vec16 v = {};
  for (std::size_t i = 0; i < lanes; i++) v[i] = row[i];
  return v;
}

int compute_ssd(std::span<const std::uint8_t> i0, std::span<const std::uint8_t> i1, std::size_t stride) {
  int sum = 0;
  for (std::size_t row = 0; row < kPatch; row++) {
    const Vec16 a = load(i0.subspan(row * stride), 16);
    const Vec16 b = load(i1.subspan(row * stride), 16);
    for (std::size_t x = 0; x < kPatch; x++) {
      const int d = a[x] - b[x];
      sum += d * d;
    }
  }
  return sum;
}

int main() {
  const std::size_t stride = kPatch + 1;
  std::vector<std::uint8_t> first(stride * (kPatch + 1), 9), second(stride * (kPatch + 1), 7);
  std::printf("%d\n", compute_ssd(first, second, stride));
  std::vector<std::uint8_t> last(stride * kPatch, 5);
  std::printf("%d\n", compute_ssd(last, second, stride));
}
