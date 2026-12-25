// project: OpenTTD
// ref: https://github.com/OpenTTD/OpenTTD/commit/0c6426cb2d180d4bcb4d49f6d62dcc62fffe2af4
// fix: test for empty first
#include <cstdio>
#include <vector>

struct SpriteGroup {
  std::vector<int> loaded;
  std::vector<int> loading;
};

int resolve(const SpriteGroup &group, int cargo) {
  if (cargo > 0 && !group.loaded.empty()) return group.loaded[0];
  if (!group.loading.empty()) return group.loading[0];
  return -1;
}

int main() {
  SpriteGroup group;
  group.loaded.push_back(12);
  int a = resolve(group, 1), b = resolve(group, 0);
  std::printf("%d %d\n", a, b);
}
