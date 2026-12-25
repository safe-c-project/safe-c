// project: LLVM (LLDB)
// ref: https://github.com/llvm/llvm-project/commit/73a28f06432890797883f47227f1322851149237
// cause: a StringRef is made from a std::string returned by value
#include <cstdio>
#include <string>
#include <string_view>

class FileSpec {
public:
  explicit FileSpec(std::string dir) : dir_(std::move(dir)) {}
  std::string path() const { return dir_ + "/overlay-root-directory"; }

private:
  std::string dir_;
};

bool is_under(std::string_view root, std::string_view file) { return file.substr(0, root.size()) == root; }

int main() {
  FileSpec overlay(std::string("/private/var/folders/reproducer"));
  std::string_view root = overlay.path();
  std::printf("%d\n", is_under(root, "/private/var/folders/reproducer/overlay-root-directory/a.c") ? 1 : 0);
}
