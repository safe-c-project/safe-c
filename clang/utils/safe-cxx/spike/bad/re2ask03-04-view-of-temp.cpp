// expect: temporary object does not live long enough
// Ask 03/07 hostile: a view of a temporary string, with -Wdangling-gsl lowered.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic ignored "-Wdangling-gsl"
#pragma clang diagnostic ignored "-Wdangling"
int main() {
  std::string_view v = std::string(40, 0x61);
  return v[3];
}
