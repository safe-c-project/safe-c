// project: MilkyTracker
// ref: https://github.com/milkytracker/MilkyTracker/commit/7afd55c42ad80d01a339197a2d8b5461d214edaf
// cause: CVE-2020-15569: the destructor frees the mixer and then asks it whether the player is still registered
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Player {
  std::string name;
};

struct Mixer {
  std::vector<std::string> devices;
  bool active = true;
  bool is_registered(const Player &p) const {
    for (const std::string &d : devices)
      if (d == p.name) return true;
    return false;
  }
};

class PlayerGeneric {
public:
  explicit PlayerGeneric(const std::string &name) : mixer(std::make_unique<Mixer>()), player(std::make_unique<Player>()) {
    player->name = name;
    mixer->devices.push_back(name);
  }
  ~PlayerGeneric() {
    if (!mixer) return;
    Mixer &m = *mixer;
    mixer.reset();
    if (player && m.active && m.is_registered(*player)) std::printf("remove %s\n", player->name.c_str());
    player.reset();
  }

private:
  std::unique_ptr<Mixer> _Nullable mixer;
  std::unique_ptr<Player> _Nullable player;
};

int main() {
  PlayerGeneric player(std::string("a player with a long device name"));
  std::printf("playing\n");
}
