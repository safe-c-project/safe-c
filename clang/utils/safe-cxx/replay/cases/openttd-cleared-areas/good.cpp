// project: OpenTTD
// ref: https://github.com/OpenTTD/OpenTTD/commit/6a3d411fa1a77a713fe7e21012c412740433b793
// fix: keep the index
#include <cstdio>
#include <vector>

struct ObjectArea {
  int first_tile = 0;
  int size = 0;
};
struct World {
  std::vector<ObjectArea> cleared;
  int terraform(int tile) {
    cleared.push_back(ObjectArea{tile, 1});
    cleared.push_back(ObjectArea{tile + 1, 1});
    return 25;
  }
};

int build_tunnel(World &w, int end) {
  w.cleared.push_back(ObjectArea{end, 4});
  std::size_t index = w.cleared.size() - 1;
  int old_first_tile = w.cleared[index].first_tile;
  w.cleared[index].first_tile = -1;
  int cost = w.terraform(end);
  w.cleared[index].first_tile = old_first_tile;
  return cost;
}

int main() {
  World w;
  int cost = build_tunnel(w, 40);
  std::printf("%d %d\n", cost, w.cleared[0].first_tile);
}
