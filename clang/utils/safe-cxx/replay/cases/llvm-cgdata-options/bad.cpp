// project: LLVM (llvm-cgdata)
// ref: https://github.com/llvm/llvm-project/commit/6a21dfaac66ffa39dc7faaec1cd7932099c052d4
// cause: an options object keeps views of strings owned by an argument parser that is gone after parsing
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

struct ArgList {
  std::vector<std::string> values;
};
struct Options {
  std::string_view output_filename;
};

Options parse_args(int count) {
  ArgList args;
  for (int i = 0; i < count; ++i) args.values.push_back(std::string("/tmp/codegen-data/merged-output-file-") + std::to_string(i));
  Options o;
  o.output_filename = args.values.back();
  return o;
}

int main() {
  Options o = parse_args(3);
  std::size_t dashes = 0;
  for (char c : o.output_filename)
    if (c == '-') ++dashes;
  std::printf("%zu\n", dashes);
}
