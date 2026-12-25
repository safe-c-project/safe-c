// project: LLVM (LinkerWrapper)
// ref: https://github.com/llvm/llvm-project/commit/9bdeab1e7b25240d9282dbdc3617aaade195d62e
// fix: keep the strings in the argument storage
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

std::vector<std::string> ptxas_options(int n) {
  std::vector<std::string> v;
  for (int i = 0; i < n; ++i) v.push_back(std::string("--maxrregcount-with-a-long-spelling=") + std::to_string(i));
  return v;
}

std::size_t command_length(const std::vector<std::string_view> &args) {
  std::size_t n = 0;
  for (std::string_view a : args)
    for (char c : a)
      if (c != ' ') ++n;
  return n;
}

int main() {
  std::vector<std::string_view> cmd_args;
  cmd_args.push_back("clang");
  std::vector<std::string> saved = ptxas_options(3);
  for (const std::string &arg : saved) {
    cmd_args.push_back("-Xcuda-ptxas");
    cmd_args.push_back(arg);
  }
  std::printf("%zu\n", command_length(cmd_args));
}
