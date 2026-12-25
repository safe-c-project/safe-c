// project: LLVM (clangd)
// ref: https://github.com/llvm/llvm-project/commit/edba2864a7a86a97276c555d02276712e45d60fc
// cause: a view parameter is re-pointed at a buffer declared in an inner scope
#include <cstdio>
#include <string>
#include <string_view>

std::size_t match_path(std::string_view file) {
  if (file.find('\\') != std::string_view::npos) {
    std::string posix(file);
    for (char &c : posix)
      if (c == '\\') c = '/';
    file = posix;
  }
  std::size_t slashes = 0;
  for (char c : file)
    if (c == '/') ++slashes;
  return slashes;
}

int main() { std::printf("%zu\n", match_path("C:\\projects\\clangd\\a-long-path\\config.yaml")); }
