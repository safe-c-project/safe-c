// expect: using a directory iterator other than as a range-for range
// Stepping a directory iterator by hand: *it at the end is not checked.
#include <filesystem>
#include <string>
int main() {
  std::filesystem::directory_iterator it("/tmp");
  ++it;
  return (int)it->path().string().size();
}
