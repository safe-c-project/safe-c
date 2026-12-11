// expect: std::bit_cast to or from a type other than integers
// A struct with padding: its padding bytes are indeterminate (#197).
#include <bit>
#include <cstdint>
struct Padded { std::uint8_t tag = 0; std::uint32_t value = 0; };
std::uint64_t from_padded(Padded p) { return std::bit_cast<std::uint64_t>(p); }
int main() { return 0; }
