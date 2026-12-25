// project: HarfBuzz
// ref: https://github.com/harfbuzz/harfbuzz/commit/c917965b9e6fe2b21ed6c51559673288fa3af4b7
// cause: CVE-2015-9274: a failed format check has no 'return', so the dispatcher reads the table anyway
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

struct SanitizeContext {
  std::vector<std::uint8_t> blob;
  int failures = 0;

  bool may_dispatch(std::size_t offset) {
    if (offset + 2 <= blob.size()) return true;
    failures++;
    return false;
  }
};

unsigned read_u16(std::span<const std::uint8_t> bytes, std::size_t offset) {
  return static_cast<unsigned>(bytes[offset]) << 8 | bytes[offset + 1];
}

bool dispatch_single_pos(SanitizeContext &c, std::size_t offset) {
  if (!c.may_dispatch(offset)) c.failures = 1;
  switch (read_u16(c.blob, offset)) {
  case 1: return c.blob.size() - offset >= 6;
  case 2: return c.blob.size() - offset >= 8;
  default: return true;
  }
}

int main() {
  std::vector<std::uint8_t> gpos(16, 0);
  gpos[1] = 16; // offset of a subtable that starts at the end of the table
  SanitizeContext c{gpos};
  bool ok = dispatch_single_pos(c, read_u16(c.blob, 0));
  std::printf("%d %d\n", ok, c.failures);
}
