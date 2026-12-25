// project: Godot
// ref: https://github.com/godotengine/godot/commit/75333f5990bbe88faba9d0dc97513da120dad78f
// cause: the error message reads the method's name after the method was freed
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <string_view>

struct MethodBind {
  std::string name;
};
class Extension {
public:
  bool bind_method(std::unique_ptr<MethodBind> method) {
    if (!method) return false;
    const std::string &name = method->name;
    if (members_.contains(name)) {
      method.reset();
      std::printf("already has member '%s'\n", name.c_str());
      return false;
    }
    members_.insert_or_assign(name, 1);
    return true;
  }

private:
  std::map<std::string, int> members_;
};

int main() {
  Extension e;
  auto make = [] { return std::make_unique<MethodBind>(MethodBind{std::string("a_long_method_name_in_the_extension")}); };
  bool first = e.bind_method(make());
  bool second = e.bind_method(make());
  std::printf("%d %d\n", first ? 1 : 0, second ? 1 : 0);
}
