// project: LLVM
// ref: https://github.com/llvm/llvm-project/commit/1f59d9937f80b89da88796093142cfd16da712d5
// fix: look the slot up again after the recursive call
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

// Open-addressed tables keep entries in one buffer, so an insert can move them.
struct FlatMap {
  std::vector<std::pair<int, std::string>> entries;

  bool contains(int key) const {
    for (const auto &e : entries)
      if (e.first == key) return true;
    return false;
  }
  std::string &operator[](int key) {
    for (auto &e : entries)
      if (e.first == key) return e.second;
    entries.push_back({key, std::string()});
    return entries.back().second;
  }
};

std::string value_for_block(int block, FlatMap &phis) {
  if (phis.contains(block)) return phis[block];
  if (block == 0) {
    phis[block] = std::string("entry");
    return phis[block];
  }
  std::string from_dominator = value_for_block(block / 2, phis);
  phis[block] = from_dominator + ".lcssa";
  return phis[block];
}

int main() {
  FlatMap phis;
  std::string v = value_for_block(40, phis);
  std::printf("%s %zu\n", v.c_str(), phis.entries.size());
}
