// bit_ceil is undefined when the result does not fit (issue #140).
// expect: 'bit_ceil' is not allowed
#include <bit>
unsigned f(unsigned u) { return std::bit_ceil(u); }
