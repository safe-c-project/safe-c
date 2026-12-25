// project: Battle for Wesnoth
// ref: https://github.com/wesnoth/wesnoth/commit/79ea7e01d2a49c7577fcb63e3ec23b90c5c8c1fd
// cause: the insertion iterator is used after vector::insert reallocated
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

struct Game {
  int id = 0;
  std::string name;
};

void sync(std::vector<Game> &games, const std::vector<Game> &remote) {
  auto it = games.begin();
  for (const Game &g : remote) {
    if (it != games.end() && it->id == g.id) {
      ++it;
      continue;
    }
    games.insert(it, g);
    ++it;
  }
}

int main() {
  std::vector<Game> games, remote;
  games.push_back(Game{2, std::string("two player blitz")});
  games.push_back(Game{4, std::string("four player isar")});
  for (int i = 1; i < 6; ++i) remote.push_back(Game{i, std::string("remote game")});
  sync(games, remote);
  std::printf("%zu\n", games.size());
}
