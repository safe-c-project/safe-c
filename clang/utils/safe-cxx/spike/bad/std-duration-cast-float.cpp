// A floating-point count out of the integer range is undefined (issue #141).
// expect: 'duration_cast' is not allowed
#include <chrono>
std::chrono::seconds f(std::chrono::duration<double> d) {
  return std::chrono::duration_cast<std::chrono::seconds>(d);
}
