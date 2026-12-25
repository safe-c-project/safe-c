// project: Godot
// ref: https://github.com/godotengine/godot/commit/83ae7c94eff190e563acb1df6e241ec70e3da278
// fix: the function owns what it needs
#include <cstdio>
#include <memory>
#include <string>

struct Script {
  std::string path;
};
class FunctionRef {
public:
  explicit FunctionRef(const Script &script) : path_(script.path) {}
  ~FunctionRef() { std::printf("released for %s\n", path_.c_str()); }

private:
  std::string path_;
};
struct Callable {
  std::unique_ptr<FunctionRef> _Nullable function;
  std::unique_ptr<Script> _Nullable script;
};

int main() {
  Callable c;
  c.script = std::make_unique<Script>(Script{std::string("res://scenes/a_long_script_name.gd")});
  if (c.script) {
    const Script &script = *c.script;
    c.function = std::make_unique<FunctionRef>(script);
    std::printf("%s\n", script.path.c_str());
  }
}
