// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/00e422fe1ebf617933bf7ae06e462a5332182d94
// cause: a byte span is taken from a formatted temporary string
#include <cstdio>
#include <span>
#include <string>

struct Field {
  std::string name;
  std::string contents;
};

unsigned checksum(std::span<const char> bytes) {
  unsigned sum = 0;
  for (char c : bytes) sum = sum * 31u + static_cast<unsigned char>(c);
  return sum;
}

int main() {
  Field f{std::string("ENCODER"), std::string("a reference encoder, version 1.2.3")};
  const std::span<const char> serialized(f.name + "=" + f.contents);
  std::printf("%zu %u\n", serialized.size(), checksum(serialized));
}
