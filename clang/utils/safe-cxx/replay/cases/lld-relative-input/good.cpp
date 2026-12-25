// project: LLVM (LLD)
// ref: https://github.com/llvm/llvm-project/commit/773a14b324187c9189f318714f4282211bcc6cb9
// fix: store an owned copy
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

void add_file(std::vector<std::string> &files, std::string_view path) { files.push_back(std::string(path)); }

void parse_input(std::vector<std::string> &files, const std::string &directory) {
  std::string path = directory + "/relative/input/file/with/a/long/name.o";
  add_file(files, path);
}

int main() {
  std::vector<std::string> files;
  parse_input(files, std::string("/build/linker/scripts"));
  std::size_t slashes = 0;
  for (std::string_view f : files)
    for (char c : f)
      if (c == '/') ++slashes;
  std::printf("%zu\n", slashes);
}
