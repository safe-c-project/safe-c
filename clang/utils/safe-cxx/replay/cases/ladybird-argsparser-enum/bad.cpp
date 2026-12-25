// project: Ladybird
// ref: https://github.com/LadybirdBrowser/ladybird/commit/1b9ff8789e00b9fa4724b22284d4d85f11c95706
// cause: an option's stored callback captures a parameter by reference
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

struct Option {
  std::string name;
  std::function<int(int)> accept_value;
};
class ArgsParser {
public:
  void add_enum_option(std::string name, int new_value) {
    options_.push_back(Option{std::move(name), [&](int current) { return current | new_value; }});
  }
  int parse(int value) const {
    for (const Option &o : options_) value = o.accept_value(value);
    return value;
  }

private:
  std::vector<Option> options_;
};

int main() {
  ArgsParser p;
  p.add_enum_option(std::string("--color"), 4);
  p.add_enum_option(std::string("--plain"), 8);
  std::printf("%d\n", p.parse(0));
}
