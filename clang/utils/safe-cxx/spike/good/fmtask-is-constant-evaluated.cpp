// std::is_constant_evaluated and its builtin read a compile-time flag only.
#include <type_traits>
constexpr int pick() {
  if (std::is_constant_evaluated())
    return 1;
  return __builtin_is_constant_evaluated() ? 2 : 3;
}
static_assert(pick() == 1);
int main() { return pick() == 3 ? 0 : 1; }
