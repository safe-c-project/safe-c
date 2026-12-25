// project: LLVM (Clang)
// ref: https://github.com/llvm/llvm-project/commit/08124b704f9412c1be116d791eefdf01f4c588e1
// cause: a trace scope's name callback deserializes more entries while a pointer into the lookup table is held
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

struct Table {
  std::vector<int> hashes;
};
class Reader {
public:
  void add(int decl, int hash) {
    lookups_.push_back({decl, Table{}});
    lookups_.back().second.hashes.push_back(hash);
  }
  std::string name_for_diagnostic(int decl) {
    add(decl + 100, 1);
    return std::string("specialization of ") + std::to_string(decl);
  }
  int load_specializations(int decl) {
    for (std::size_t i = 0; i < lookups_.size(); ++i) {
      if (lookups_[i].first != decl) continue;
      const Table &table = lookups_[i].second;
      std::string trace = name_for_diagnostic(decl);
      std::printf("%s\n", trace.c_str());
      return table.hashes[0];
    }
    return -1;
  }

private:
  std::vector<std::pair<int, Table>> lookups_;
};

int main() {
  Reader r;
  r.add(7, 1234);
  std::printf("%d\n", r.load_specializations(7));
}
