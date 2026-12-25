// project: RetDec
// ref: https://github.com/avast/retdec/commit/517298bafaaff0a8e3dd60dd055a67c41b545807
// cause: CVE-2020-23907: the address lies before the first function, so the iterator that upper_bound returns is begin and is decremented
#include <cstdint>
#include <cstdio>
#include <memory>
#include <set>
#include <vector>

struct Decoder {
  std::set<std::uint64_t> function_starts;

  bool can_split_on(std::uint64_t address, const std::vector<std::uint64_t> &branches) const {
    for (std::uint64_t branch : branches) {
      auto up = function_starts.upper_bound(branch);
      --up;
      const std::uint64_t function = *up;
      if (function != address) return false;
    }
    return true;
  }
};

int main() {
  auto decoder = std::make_unique<Decoder>();
  decoder->function_starts.insert(0x1000);
  decoder->function_starts.insert(0x2000);
  std::printf("%d\n", decoder->can_split_on(0x1000, std::vector<std::uint64_t>{0x1010, 0x1020}));
  std::printf("%d\n", decoder->can_split_on(0x1000, std::vector<std::uint64_t>{0x400}));
}
