// run:
// r22: libc++ converts a duration<double> of 1e30 to seconds inside chrono::floor; Safe C++ saturates the
// conversion (fptosi.sat) at every optimization level, so it is defined and the result is INT64_MAX.
#include <chrono>
#include <cstdint>
int main() {
  std::chrono::duration<double> d{1e30};
  return std::chrono::floor<std::chrono::seconds>(d).count() == INT64_MAX ? 0 : 1;
}
