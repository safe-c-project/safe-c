// project: OpenMPT
// ref: https://github.com/OpenMPT/openmpt/commit/b60b322cf9f0ffa624018f1bb9783edf0dc908c3
// cause: CVE-2018-6611: the loop bounds check adds two 32 bit numbers, which wrap, so the slice is copied from outside the sample
#include <cstdint>
#include <cstdio>
#include <vector>

struct Loop {
  std::uint32_t start = 0;
  std::uint32_t length = 0;
};

using Sample = std::vector<std::int8_t>;

Sample convert_loop_sequence(const Sample &sample, const std::vector<Loop> &loops) {
  const std::uint32_t total = static_cast<std::uint32_t>(sample.size());
  Sample result;
  for (const Loop &loop : loops) {
    if (loop.start + loop.length > total) break;
    for (std::uint32_t i = 0; i < loop.length; i++) result.push_back(sample[loop.start + i]);
  }
  return result;
}

int main() {
  Sample sample(1000, 3);
  std::vector<Loop> loops;
  loops.push_back(Loop{10, 100});
  loops.push_back(Loop{0xffffff00u, 0x140});
  Sample converted = convert_loop_sequence(sample, loops);
  std::printf("%zu\n", converted.size());
}
