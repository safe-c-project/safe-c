// project: LLVM (clang-apply-replacements)
// ref: https://github.com/llvm/llvm-project/commit/54110b8aa01073c428c636951511c2dc710c4a32
// fix: a set that owns its strings
#include <cstdio>
#include <set>
#include <string>
#include <string_view>

std::string file_path(int i) { return std::string("/src/project/lib/a-long-directory/File") + std::to_string(i % 2) + ".cpp"; }

int main() {
  std::set<std::string> warned;
  int warnings = 0;
  for (int i = 0; i < 4; ++i) {
    std::string path = file_path(i);
    if (!warned.contains(path)) {
      warned.insert(path);
      ++warnings;
    }
  }
  std::printf("%d\n", warnings);
}
