// project: ICU
// ref: https://github.com/unicode-org/icu/pull/886
// fix: CVE-2020-21913: keep the command until the function returns
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>

int run_command(std::string_view command) {
  std::printf("%zu characters\n", command.size());
  return command.find("missing") == std::string_view::npos ? 0 : 127;
}

int create_with_assembly_code(const std::string &compiler, const std::string &source) {
  auto command = std::make_unique<std::string>(compiler);
  *command += " -c -o object.o ";
  *command += source;
  const std::string_view line = *command;
  const int result = run_command(line);
  if (result != 0) {
    std::printf("Error creating with assembly code. Failed command: ");
    for (char c : line) std::printf("%c", c);
    std::printf("\n");
  }
  return result;
}

int main() {
  std::printf("%d\n", create_with_assembly_code(std::string("cc"), std::string("icudt66l_dat.s")));
  std::printf("%d\n", create_with_assembly_code(std::string("missing-cc"), std::string("icudt66l_dat.s")));
}
