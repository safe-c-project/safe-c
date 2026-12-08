// bit_cast can make an invalid bool or enum (issue #140).
// expect: 'bit_cast' is not allowed
#include <bit>
bool f(unsigned char c) { return std::bit_cast<bool>(c); }
