// expect: a range-for loop whose iterator holds a borrow inside a class
// Round 24: a range-for loop over std::filesystem::path while the body changes the path.
#include <filesystem>
#include <string>
static void grow(std::filesystem::path &p) { p = std::filesystem::path("q"); }
int main() {
  std::filesystem::path p(std::string(64, 'a') + "/" + std::string(64, 'b') + "/" + std::string(64, 'c'));
  int n = 0;
  for (const auto &e : p) {
    grow(p);
    n += (int)e.native().size();
  }
  return n & 1;
}
