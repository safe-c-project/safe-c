// project: LLVM (VPlan)
// ref: https://github.com/llvm/llvm-project/commit/1091fad31a83d5ab87eb6fa11fe3bdb3f0d152ea
// cause: a range-for loop walks an adaptor over a temporary vector
#include <cstdio>
#include <span>
#include <string>
#include <vector>

std::vector<std::string> predecessors(int n) {
  std::vector<std::string> v;
  for (int i = 0; i < n; ++i) v.push_back(std::string("basic-block-with-a-long-name-") + std::to_string(i));
  return v;
}

std::span<const std::string> drop_front(const std::vector<std::string> &v) {
  return std::span<const std::string>(v).subspan(1);
}

int main() {
  std::size_t total = 0;
  for (const std::string &p : drop_front(predecessors(4))) {
    std::printf("%s\n", p.c_str());
    total += p.size();
  }
  std::printf("%zu\n", total);
}
