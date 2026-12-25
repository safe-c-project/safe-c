// project: PPSSPP
// ref: https://github.com/hrydgard/ppsspp/commit/b9a79b2375661da795b14d0d461f1591c0053d57
// cause: the failure callback schedules a retry, which overwrites the callback object that is running
#include <cstdio>
#include <functional>
#include <string>
#include <utility>

struct Screens;
struct Pending {
  std::string path;
  std::function<void(Screens &, bool)> callback;
};
struct Screens {
  Pending pending;
  int retries = 0;
  void request(Pending p) { pending = std::move(p); }
  void fail() {
    pending.callback(*this, false);
    pending = Pending{};
  }
};

int main() {
  Screens s;
  std::string path("ms0:/PSP/PPSSPP_STATE/a-long-savestate-screenshot-name.jpg");
  s.request(Pending{path, [path](Screens &screens, bool ok) {
                      screens.request(Pending{std::string("retry"), [](Screens &, bool) {}});
                      ++screens.retries;
                      std::printf("%d failed for %s\n", ok ? 1 : 0, path.c_str());
                    }});
  s.fail();
  std::printf("%d\n", s.retries);
}
