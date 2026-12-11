// main reads its arguments as argv[i]: each is a C string, and i is checked
// against argc when it runs.
#include <string>
#include <string_view>
#include <vector>
int run(const std::vector<std::string> &args) { return (int)args.size(); }
int main(int argc, char *argv[]) {
  std::vector<std::string> args;
  for (int i = 0; i < argc; ++i)
    args.push_back(argv[i]);
  std::string_view name = argv[0];
  if (args.size() == 2 && args.at(1) == "extra")
    return (int)name.size();
  return run(args);
}
