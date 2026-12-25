// project: Node.js
// ref: https://github.com/nodejs/node/commit/f71d6441ced93dd6f5e4386c5fb4de0fe146768a
// cause: a cache lookup is done before parsing runs user code that can clear the cache
#include <cstdio>
#include <functional>
#include <string>
#include <unordered_map>

struct Library;
struct Signature {
  std::function<void(Library &)> getter;
};
struct Library {
  std::unordered_map<std::string, std::string> functions;
  void close() { functions.clear(); }
  void prepare(const std::string &name, const Signature &sig) {
    if (!functions.contains(name)) return;
    const std::string &stub = functions.at(name);
    sig.getter(*this);
    std::printf("cached %s\n", stub.c_str());
  }
};

int main() {
  Library lib;
  lib.functions[std::string("add")] = std::string("int32 add(int32, int32) prepared stub");
  Signature sig{[](Library &l) { l.close(); }};
  lib.prepare(std::string("add"), sig);
  std::printf("%zu\n", lib.functions.size());
}
