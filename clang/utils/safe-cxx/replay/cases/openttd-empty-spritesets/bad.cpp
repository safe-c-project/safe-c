// project: OpenTTD
// ref: https://github.com/OpenTTD/OpenTTD/commit/0c6426cb2d180d4bcb4d49f6d62dcc62fffe2af4
// cause: the first element of a list is read although a content file may provide none
#include <cstdio>
#include <vector>

struct SpriteGroup {
  std::vector<int> loaded;
  std::vector<int> loading;
};

int resolve(const SpriteGroup &group, int cargo) {
  if (cargo > 0) return group.loaded[0];
  return group.loading[0];
}

int main() {
  SpriteGroup group;
  group.loaded.push_back(12);
  int a = resolve(group, 1), b = resolve(group, 0);
  std::printf("%d %d\n", a, b);
}
