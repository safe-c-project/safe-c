// project: OpenRCT2
// ref: https://github.com/OpenRCT2/OpenRCT2/commit/d2ab49a2678a6d66fca13ecfaf5c0d50e6aeb743
// fix: do not touch the list while jobs run
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

struct Window {
  std::string title;
};

int main() {
  std::vector<Window> windows;
  windows.push_back(Window{std::string("the title window with a long caption")});
  windows.shrink_to_fit();
  int drawn = 0;
  windows.push_back(Window{std::string("the progress window with a long caption")});
  for (const Window &w : windows) {
    std::printf("%s\n", w.title.c_str());
    ++drawn;
  }
  std::printf("%d\n", drawn);
}
