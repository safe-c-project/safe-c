// expect: a static or global that holds a reference, pointer, view or iterator
// A pointer that is not itself const can be set later, here to a buffer that
// is gone before std::string reads it.
#include <string>
const char* kMsg = "bad file";
void point_at_temp() {
  std::string t(40, 'x');
  kMsg = t.c_str();
}
int main() {
  point_at_temp();
  std::string s(kMsg);
  return (int)s.size();
}
