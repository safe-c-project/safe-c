// project: LLVM (MLIR)
// ref: https://github.com/llvm/llvm-project/commit/55292e9ee152e4421b5e52e6a9247d479abdb0e1
// fix: assign the entry through the map
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

using Ops = std::vector<std::string>;

void replace_payload(std::map<int, Ops> &mappings, int handle, const std::string &from, const std::string &to) {
  Ops &association = mappings.at(handle);
  Ops updated;
  for (const std::string &op : association) updated.push_back(op == from ? to : op);
  mappings.at(handle) = updated;
  std::printf("first op is %s\n", mappings.at(handle).front().c_str());
}

int main() {
  std::map<int, Ops> mappings;
  Ops ops;
  ops.push_back(std::string("linalg.matmul with a long operand list"));
  ops.push_back(std::string("linalg.generic with a long operand list"));
  mappings.insert_or_assign(3, ops);
  std::string from("linalg.generic with a long operand list"), to("scf.for");
  replace_payload(mappings, 3, from, to);
  std::printf("%zu\n", mappings.at(3).size());
}
