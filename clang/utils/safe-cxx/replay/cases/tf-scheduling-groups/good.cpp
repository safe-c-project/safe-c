// project: TensorFlow (XLA)
// ref: https://github.com/tensorflow/tensorflow/commit/7ab108c389fa500439c549a6da5297a031aa87c4
// fix: erase_if on both levels
#include <cstdio>
#include <map>
#include <string>
#include <vector>

using Groups = std::map<std::string, std::map<int, std::vector<int>>>;

void drop_trivial(Groups &groups) {
  for (auto &group : groups) std::erase_if(group.second, [](const auto &e) { return e.second.size() < 2; });
  std::erase_if(groups, [](const auto &g) { return g.second.empty(); });
}

int main() {
  Groups g;
  g[std::string("group-a")][1].push_back(10);
  g[std::string("group-b")][1].push_back(20);
  g[std::string("group-b")][1].push_back(21);
  g[std::string("group-c")][2].push_back(30);
  drop_trivial(g);
  std::printf("%zu\n", g.size());
}
