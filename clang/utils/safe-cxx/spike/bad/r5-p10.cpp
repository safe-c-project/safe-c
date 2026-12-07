// expect: catching by non-const reference
#include <string>
#include <string_view>
int main() {
  int r = 0;
  try {
    throw std::string(100, 'x');
  } catch (std::string &s) {
    std::string_view sv = s;
    try {
      throw;
    } catch (std::string &t) {
      t.clear();
      t.shrink_to_fit();
      r = sv[50];
    }
  }
  return r;
}
