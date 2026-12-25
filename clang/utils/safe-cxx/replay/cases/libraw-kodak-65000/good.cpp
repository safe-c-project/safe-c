// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/d13e8f6d1e987b7491182040a188c16a395f1d21
// fix: CVE-2017-14608: check the index and report corrupt data
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

struct Decoder {
  std::vector<std::uint16_t> curve;
  int errors = 0;

  Decoder() : curve(0x10000) {
    for (std::size_t i = 0; i < curve.size(); i++) curve[i] = static_cast<std::uint16_t>(i >> 4);
  }

  std::vector<std::uint16_t> kodak_65000_row(const std::vector<int> &differences) {
    std::array<int, 2> predictor = {0, 0};
    std::vector<std::uint16_t> row(differences.size());
    for (std::size_t i = 0; i < differences.size(); i++) {
      predictor[i & 1] += differences[i];
      const int index = predictor[i & 1];
      if (index >= 0 && index <= 0xffff)
        row[i] = curve[static_cast<std::size_t>(index)];
      else
        errors++;
      if (row[i] >> 12) errors++;
    }
    return row;
  }
};

int main() {
  Decoder decoder;
  std::vector<int> differences = {100, 200, 32767, 5, 32767, 5};
  std::vector<std::uint16_t> row = decoder.kodak_65000_row(differences);
  std::printf("%zu %d\n", row.size(), decoder.errors);
}
