// project: Hyprland
// ref: https://github.com/hyprwm/Hyprland/commit/409ff027f8adaba73ccf827eaa7856175fa7764d
// fix: read the flag before the callback
#include <cstdio>
#include <functional>
#include <map>
#include <string>

struct Manager;
struct Animation {
  std::string curve;
  std::function<void(Manager &)> on_end;
  bool remove_after_run = false;
};
struct Manager {
  std::map<int, Animation> animations;
  int finished = 0;
  void on_animation_end(int id) {
    bool remove = animations.at(id).remove_after_run;
    std::function<void(Manager &)> on_end = animations.at(id).on_end;
    on_end(*this);
    if (remove) animations.erase(id);
    ++finished;
  }
};

int main() {
  Manager m;
  m.animations.insert_or_assign(1, Animation{std::string("easeOutQuint"), [](Manager &mgr) { mgr.animations.clear(); }, false});
  m.on_animation_end(1);
  std::printf("%d %zu\n", m.finished, m.animations.size());
}
