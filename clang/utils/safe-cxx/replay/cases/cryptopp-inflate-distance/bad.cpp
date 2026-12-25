// project: Crypto++
// ref: https://github.com/weidai11/cryptopp/commit/07dbcc3d9644b18e05c1776db2a57fe04d780965
// cause: CVE-2017-9434: distance codes 30 and 31 are valid Huffman symbols but index past the 30 entry table of distances
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

struct DistanceTable {
  std::vector<unsigned> starts;
  std::vector<unsigned> extra_bits;
  DistanceTable() {
    unsigned start = 1;
    for (unsigned code = 0; code < 30; code++) {
      unsigned bits = code < 4 ? 0 : code / 2 - 1;
      starts.push_back(start);
      extra_bits.push_back(bits);
      start += 1u << bits;
    }
  }
};

unsigned decode_distance(const DistanceTable &table, unsigned code, unsigned extra) {
  const unsigned bits = code >= table.extra_bits.size() ? table.extra_bits[29] : table.extra_bits[code];
  return (extra & ((1u << bits) - 1)) + table.starts[code];
}

int main() {
  const DistanceTable table;
  try {
    std::printf("%u\n", decode_distance(table, 5, 1));
    std::printf("%u\n", decode_distance(table, 30, 1));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
