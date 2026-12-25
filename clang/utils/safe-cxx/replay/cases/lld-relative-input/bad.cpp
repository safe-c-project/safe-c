// project: LLVM (LLD)
// ref: https://github.com/llvm/llvm-project/commit/773a14b324187c9189f318714f4282211bcc6cb9
// cause: a local path buffer is passed by view to a function that stores the view
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

void add_file(std::vector<std::string_view> &files, std::string_view path [[clang::lifetime_capture_by(files)]]) {
  files.push_back(path);
}

void parse_input(std::vector<std::string_view> &files, const std::string &directory) {
  std::string path = directory + "/relative/input/file/with/a/long/name.o";
  add_file(files, path);
}

int main() {
  std::vector<std::string_view> files;
  parse_input(files, std::string("/build/linker/scripts"));
  std::size_t slashes = 0;
  for (std::string_view f : files)
    for (char c : f)
      if (c == '/') ++slashes;
  std::printf("%zu\n", slashes);
}
