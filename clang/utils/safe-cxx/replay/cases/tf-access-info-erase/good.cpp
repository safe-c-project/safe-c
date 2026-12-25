// project: TensorFlow
// ref: https://github.com/tensorflow/tensorflow/commit/da8f30ee3dbd35380eeb230e70d6aa1c1e821a00
// fix: remove_if
#include <cstdio>
#include <map>
#include <string>

struct AccessInfo {
  std::string resource;
  int reads = 0;
  int writes = 0;
};

void drop_read_only(std::map<int, AccessInfo> &infos) {
  std::erase_if(infos, [](const auto &entry) { return entry.second.writes == 0; });
}

int main() {
  std::map<int, AccessInfo> infos;
  infos.insert_or_assign(1, AccessInfo{std::string("variable/kernel"), 2, 0});
  infos.insert_or_assign(2, AccessInfo{std::string("variable/bias"), 1, 1});
  infos.insert_or_assign(3, AccessInfo{std::string("variable/step"), 1, 0});
  drop_read_only(infos);
  std::printf("%zu\n", infos.size());
}
