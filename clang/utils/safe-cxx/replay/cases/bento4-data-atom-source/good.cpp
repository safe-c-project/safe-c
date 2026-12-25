// project: Bento4
// ref: https://github.com/axiomatic-systems/Bento4/commit/41cad602709436628f07b4c4f64e9ff7a611f687
// fix: CVE-2017-14641: give the member a value in every constructor, modelled as a flag next to the owned stream
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>

struct ByteStream {
  std::vector<std::uint8_t> bytes;
  std::size_t size() const { return bytes.size(); }
};

class DataAtom {
public:
  explicit DataAtom(std::size_t atom_size) {
    if (atom_size < 16) return;
    owned.bytes.resize(atom_size - 16);
    has_source = true;
  }
  DataAtom(const DataAtom &) = delete;
  DataAtom &operator=(const DataAtom &) = delete;

  std::size_t load_bytes() const {
    return has_source ? owned.size() : 0;
  }

private:
  ByteStream owned;
  bool has_source = false;
};

int main() {
  auto big = std::make_unique<DataAtom>(64);
  std::printf("%zu\n", big->load_bytes());
  auto truncated = std::make_unique<DataAtom>(10);
  std::printf("%zu\n", truncated->load_bytes());
}
