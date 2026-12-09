// std::bit_cast between integers, float and double, and arrays of them (#197).
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
float via_bit_cast(std::uint32_t x) { return std::bit_cast<float>(x); }
std::uint64_t bits(double d) { return std::bit_cast<std::uint64_t>(d); }
std::array<std::byte, 4> bytes(float f) { return std::bit_cast<std::array<std::byte, 4>>(f); }
int main() { return via_bit_cast(0) == 0.0f && bits(0.0) == 0 ? 0 : 1; }
