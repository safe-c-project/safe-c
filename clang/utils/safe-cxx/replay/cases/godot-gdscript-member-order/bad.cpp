// project: Godot
// ref: https://github.com/godotengine/godot/commit/83ae7c94eff190e563acb1df6e241ec70e3da278
// cause: members die in reverse order, so the script is freed before the function object that points at it
#include <cstdio>
#include <memory>
#include <string>

struct Script {
  std::string path;
};
class FunctionRef {
public:
  explicit FunctionRef(const Script &script) : script_(script) {}
  ~FunctionRef() { std::printf("released for %s\n", script_.path.c_str()); }

private:
  const Script &script_;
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
