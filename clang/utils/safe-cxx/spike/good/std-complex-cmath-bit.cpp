// Value functions of <complex>, <cmath> and <bit> (issue #140).
#include <bit>
#include <cmath>
#include <complex>
#include <cstdint>
std::complex<double> complex_ops(std::complex<double> z) {
    auto c = std::conj(z); double a = std::arg(z); double n = std::norm(z); auto p = std::proj(z);
    return c + p + std::complex<double>{a, n};
}
double cmath_ops(double x, double y, double z) {
    return std::nextafter(x, y) + std::nexttoward(x, static_cast<long double>(y)) + std::fma(x, y, z) + std::ldexp(x, 3);
}
unsigned bit_ops(std::uint32_t u) {
    unsigned sum = 0;
    sum += std::has_single_bit(u) ? 1u : 0u;
    sum += static_cast<unsigned>(std::popcount(u));
    sum += static_cast<unsigned>(std::countl_zero(u));
    sum += static_cast<unsigned>(std::countr_zero(u));
    sum += static_cast<unsigned>(std::countl_one(u));
    sum += static_cast<unsigned>(std::countr_one(u));
    sum += static_cast<unsigned>(std::bit_width(u));
    sum += std::bit_floor(u); sum += std::rotl(u, 5); sum += std::rotr(u, 5);
    return sum;
}

int main() {
  return bit_ops(6u) > 0 && cmath_ops(1.0, 2.0, 3.0) > 0 &&
                 complex_ops({1.0, 2.0}).real() != 0
             ? 0
             : 1;
}
