// project: TensorFlow (XLA)
// ref: https://github.com/tensorflow/tensorflow/commit/e80d3b46b7bac8297955b61a495d39afa06da2ed
// fix: collect the computations into a vector first
#include <cstdio>
#include <ranges>
#include <string>
#include <vector>

struct Computation {
  std::string name;
  int windows = 0;
};
struct Module {
  std::vector<Computation> computations;
  void add_embedded(const std::string &name) { computations.push_back(Computation{name, 0}); }
};

int rewrite(Module &m) {
  int changed = 0;
  std::vector<Computation> candidates;
  for (const Computation &c : m.computations)
    if (c.windows > 0) candidates.push_back(c);
  for (const Computation &c : candidates) {
    for (int i = 0; i < c.windows; ++i) {
      m.add_embedded(std::string("scan"));
      ++changed;
    }
  }
  return changed;
}

int main() {
  Module m;
  m.computations.push_back(Computation{std::string("entry_computation"), 2});
  m.computations.push_back(Computation{std::string("while_body_computation"), 3});
  int changed = rewrite(m);
  std::printf("%d %zu\n", changed, m.computations.size());
}
