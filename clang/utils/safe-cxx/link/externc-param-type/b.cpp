#include <array>
extern "C" int peek(const std::array<int, 100> &a) { return a[99]; }
