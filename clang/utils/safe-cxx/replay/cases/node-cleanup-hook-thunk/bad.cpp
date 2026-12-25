// project: Node.js
// ref: https://github.com/nodejs/node/commit/03e2b9bc42ae9c7ed4fbab5509d70fa934863c44
// cause: the hook erases its own registry entry, and the runner then reads the entry again
#include <cstdio>
#include <functional>
#include <map>
#include <string>

struct Environment;
struct Hook {
  std::string label;
  std::function<void(Environment &, int)> fun;
};
struct Environment {
  std::map<int, Hook> hooks;
  void add(int id, Hook h) { hooks.insert_or_assign(id, std::move(h)); }
  void remove(int id) { hooks.erase(id); }
  void run(int id) {
    Hook &hook = hooks.at(id);
    hook.fun(*this, id);
    std::printf("ran %s\n", hook.label.c_str());
    remove(id);
  }
};

int main() {
  Environment env;
  env.add(7, Hook{std::string("object-wrap-cleanup-hook-for-handle-seven"),
                  [](Environment &e, int id) { e.remove(id); }});
  env.run(7);
  std::printf("%zu\n", env.hooks.size());
}
