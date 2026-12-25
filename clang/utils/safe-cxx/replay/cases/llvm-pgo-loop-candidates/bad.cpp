// project: LLVM (PGO)
// ref: https://github.com/llvm/llvm-project/commit/adbd59f4af87cccaa8a4f83c35d3ceb605c3e17c
// cause: promoting one loop's candidates adds candidates for its parent loop, which grows the map under the loop
#include <array>
#include <cstdio>
#include <utility>
#include <vector>

struct Candidate {
  int load = 0;
  int store = 0;
};
// Small vectors keep their elements inside the map entry, so growing the map moves them.
struct SmallList {
  std::array<Candidate, 8> items{};
  std::size_t count = 0;
  void push(Candidate c) {
    items[count] = c;
    ++count;
  }
};
class LoopCandidates {
public:
  SmallList &operator[](int loop) {
    for (auto &e : table_)
      if (e.first == loop) return e.second;
    table_.push_back({loop, SmallList()});
    return table_.back().second;
  }

private:
  std::vector<std::pair<int, SmallList>> table_;
};

int promote(LoopCandidates &candidates, int loop) {
  int promoted = 0;
  const SmallList &own = candidates[loop];
  for (std::size_t i = 0; i < own.count; ++i) {
    Candidate c = own.items[i];
    candidates[loop / 2].push(Candidate{c.load + 1, c.store + 1});
    ++promoted;
  }
  return promoted;
}

int main() {
  LoopCandidates candidates;
  candidates[4].push(Candidate{1, 2});
  candidates[4].push(Candidate{3, 4});
  int first = promote(candidates, 4), second = promote(candidates, 1);
  std::printf("%d %d\n", first, second);
}
