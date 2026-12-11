// expect: a range-for loop whose iterator holds a borrow inside a class
// Round 24: a range-for loop over std::filesystem::path while the body changes the path.
#include <filesystem>
int main() {
  std::filesystem::path p("aaaaaaaa/bbbbbbbb/cccccccc");
  int n = 0;
  for (const auto &e : p) {
    p /= e;
    p /= e;
    n += (int)e.native().size();
    if (n > 200) break;
  }
  return n & 1;
}
