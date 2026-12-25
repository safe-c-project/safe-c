// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/da8f30ee3dbd35380eeb230e70d6aa1c1e821a00
// cause: map entries are erased in a range-for loop over the map
#include <cstdio>
#include <map>
#include <string>

struct AccessInfo {
  std::string resource;
  int reads = 0;
  int writes = 0;
};

void drop_read_only(std::map<int, AccessInfo> &infos) {
  for (auto &[id, info] : infos) {
    if (info.writes == 0) infos.erase(id);
  }
}

int main() {
  std::map<int, AccessInfo> infos;
  infos.insert_or_assign(1, AccessInfo{std::string("variable/kernel"), 2, 0});
  infos.insert_or_assign(2, AccessInfo{std::string("variable/bias"), 1, 1});
  infos.insert_or_assign(3, AccessInfo{std::string("variable/step"), 1, 0});
  drop_read_only(infos);
  std::printf("%zu\n", infos.size());
}
