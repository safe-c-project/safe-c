// A wc-like program: counts lines, words and bytes of the file named on the
// command line, reading it with std::ifstream.
// run: {}
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
int main(int argc, char **argv) {
  std::vector<std::string> args(argv, argv + argc);
  if (args.size() < 2) {
    std::printf("usage: wc FILE\n");
    return 2;
  }
  std::ifstream in(args[1]);
  if (!in.is_open()) {
    std::printf("cannot open %s\n", args[1].c_str());
    return 1;
  }
  long lines = 0, words = 0, bytes = 0;
  std::string line;
  while (std::getline(in, line)) {
    ++lines;
    bytes += (long)line.size() + 1;
    std::istringstream ws(line);
    std::string w;
    while (ws >> w)
      ++words;
  }
  in.close();
  std::printf("%ld %ld %ld %s\n", lines, words, bytes, args[1].c_str());
  return 0;
}
