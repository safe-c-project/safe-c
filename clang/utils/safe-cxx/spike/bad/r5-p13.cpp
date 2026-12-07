// expect: catching by non-const reference
#include <string>
#include <string_view>
void wipe() {
  try {
    throw;
  } catch (std::string &t) {
    t.clear();
    t.shrink_to_fit();
  }
}
int main() {
  int r = 0;
  try {
    throw std::string(100, 'x');
  } catch (const std::string &s) {
    std::string_view sv = s;
    wipe();
    r = sv[50];
  }
  return r;
}
