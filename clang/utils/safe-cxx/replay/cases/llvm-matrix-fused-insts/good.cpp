// project: LLVM (Matrix)
// ref: https://github.com/llvm/llvm-project/commit/0816bb32ac37b24d2f895f0c0464b7659fffd4fc
// fix: skip the ones in the fused set
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Instruction {
  std::string opcode;
  int operand = -1;
};
using Block = std::vector<std::unique_ptr<Instruction>>;

int lower(Block &block, const std::vector<int> &worklist) {
  int lowered = 0;
  for (int i : worklist) {
    std::size_t at = static_cast<std::size_t>(i);
    if (!block[at]) continue;
    if (block[at]->operand >= 0) block[static_cast<std::size_t>(block[at]->operand)] = nullptr;
    ++lowered;
  }
  return lowered;
}

int main() {
  Block block;
  block.push_back(std::make_unique<Instruction>(Instruction{std::string("matrix.transpose"), -1}));
  block.push_back(std::make_unique<Instruction>(Instruction{std::string("matrix.multiply"), 0}));
  std::vector<int> worklist;
  worklist.push_back(1);
  worklist.push_back(0);
  std::printf("%d\n", lower(block, worklist));
}
