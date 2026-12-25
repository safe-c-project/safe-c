// project: OpenRCT2
// ref: https://github.com/OpenRCT2/OpenRCT2/commit/9521e6cdf91228f95c0770245d0b2aaaf961be48
// fix: reset the handle when freeing
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Prototype {
  std::string class_name;
};
struct Runtime {
  std::vector<std::unique_ptr<Prototype>> heap;
};
struct ScriptClass {
  int proto = -1;
  void register_in(Runtime &r) {
    r.heap.push_back(std::make_unique<Prototype>(Prototype{std::string("ScPlayerGroupWithALongName")}));
    proto = static_cast<int>(r.heap.size()) - 1;
  }
  void unregister(Runtime &r) {
    if (proto < 0) return;
    std::printf("free %s\n", r.heap[static_cast<std::size_t>(proto)]->class_name.c_str());
    r.heap.pop_back();
    proto = -1;
  }
};

int main() {
  Runtime first, second;
  ScriptClass cls;
  cls.register_in(first);
  cls.unregister(first);
  cls.unregister(second);
  std::printf("%zu\n", first.heap.size() + second.heap.size());
}
