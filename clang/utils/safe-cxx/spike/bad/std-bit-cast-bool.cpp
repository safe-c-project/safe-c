// bit_cast can make an invalid bool or enum (issue #140).
// expect: std::bit_cast to or from a type other than integers
#include <bit>
bool f(unsigned char c) { return std::bit_cast<bool>(c); }
