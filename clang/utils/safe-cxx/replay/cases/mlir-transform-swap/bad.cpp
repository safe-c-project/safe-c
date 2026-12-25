// project: LLVM (MLIR)
// ref: https://github.com/llvm/llvm-project/commit/55292e9ee152e4421b5e52e6a9247d479abdb0e1
// cause: a reference into a map entry is swapped with a local, and the entry's old buffer dies with the local
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

using Ops = std::vector<std::string>;

void replace_payload(std::map<int, Ops> &mappings, int handle, const std::string &from, const std::string &to) {
  Ops &association = mappings.at(handle);
  const std::string &first = association.front();
  {
    Ops updated;
    for (const std::string &op : association) updated.push_back(op == from ? to : op);
    std::swap(association, updated);
  }
  std::printf("first op was %s\n", first.c_str());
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
