// A reference to argc lets it change after it is checked.
#include <string>
#include <vector>
void bump(int &n) { n += 10; }
int main(int argc, char **argv) {
  bump(argc);
  std::vector<std::string> args(argv, argv + argc);
  return (int)args.size();
}
