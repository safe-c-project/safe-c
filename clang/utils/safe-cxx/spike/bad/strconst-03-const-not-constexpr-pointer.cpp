// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
// Only const, not constexpr: a pointer set from a run-time value, here a
// string that is gone before std::string reads it.
#include <string>
const char* const kGone = std::string(40, 'x').c_str();
int main() {
  std::string s(kGone);
  return (int)s.size();
}
