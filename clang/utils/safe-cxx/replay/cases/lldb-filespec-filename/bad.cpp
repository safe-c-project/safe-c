// project: LLVM (LLDB)
// ref: https://github.com/llvm/llvm-project/commit/861adf6f34727fbcc66c64ddba916ac0bb0423c2
// cause: a view of the file name of a temporary path object
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>

std::filesystem::path program_file_spec() {
  return std::filesystem::path(std::string("/usr/local/lib/debugger/a-long-program-name-for-lldb"));
}

std::size_t dashes(std::string_view s) {
  std::size_t n = 0;
  for (char c : s)
    if (c == '-') ++n;
  return n;
}

int main() {
  std::string_view program_name = program_file_spec().native();
  std::printf("%zu %zu\n", program_name.size(), dashes(program_name));
}
