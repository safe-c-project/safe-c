// project: Cataclysm: DDA
// ref: https://github.com/CleverRaven/Cataclysm-DDA/commit/d40bba2ebc24eb21b296004ed1f5528793e7f883
// cause: a cache object returned by value refers to a local of the function that built it
#include <cstdio>
#include <functional>
#include <optional>
#include <vector>

using Parallaxes = std::vector<int>;
struct AimCache {
  int skill = 0;
  std::optional<std::reference_wrapper<const Parallaxes>> parallaxes;
};

AimCache gen_aim_mods_cache(int skill) {
  Parallaxes parallaxes;
  for (int i = 0; i < 16; ++i) parallaxes.push_back(i * skill);
  return AimCache{skill, std::cref(parallaxes)};
}

int main() {
  AimCache c = gen_aim_mods_cache(3);
  const Parallaxes &p = c.parallaxes->get();
  std::printf("%d %d\n", c.skill, p[15]);
}
