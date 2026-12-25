// project: TensorFlow (XLA)
// ref: https://github.com/tensorflow/tensorflow/commit/7ab108c389fa500439c549a6da5297a031aa87c4
// cause: erasing an emptied group in the loop over the outer map frees the node the loop is on
#include <cstdio>
#include <map>
#include <string>
#include <vector>

using Groups = std::map<std::string, std::map<int, std::vector<int>>>;

void drop_trivial(Groups &groups) {
  std::vector<int> trivial;
  for (auto &group : groups) {
    std::map<int, std::vector<int>> &by_computation = group.second;
    trivial.clear();
    for (const auto &entry : by_computation)
      if (entry.second.size() < 2) trivial.push_back(entry.first);
    for (int c : trivial) by_computation.erase(c);
    if (by_computation.empty()) groups.erase(std::string(group.first));
  }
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
