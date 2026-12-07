// Lists a directory, makes and removes files and directories with std::filesystem.
// run:
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
namespace fs = std::filesystem;
int main() {
  fs::path root = fs::temp_directory_path() / "safecxx-io-dir";
  std::error_code ec;
  fs::remove_all(root, ec);
  if (!fs::create_directories(root / "sub"))
    return 1;
  { std::ofstream a(root / "a.txt"); a << "aaa"; }
  { std::ofstream b(root / "sub" / "b.log"); b << "b"; }
  std::vector<std::string> names;
  for (const fs::directory_entry &e : fs::directory_iterator(root))
    names.push_back(e.path().filename().string());
  std::ranges::sort(names);
  for (const std::string &n : names)
    std::printf("%s\n", n.c_str());
  int files = 0;
  for (const auto &e : fs::recursive_directory_iterator(root)) {
    if (e.is_regular_file())
      ++files;
    std::printf("%s %s\n", e.path().extension().string().c_str(),
                e.path().parent_path().filename().string().c_str());
  }
  if (!fs::exists(root / "a.txt") || !fs::is_directory(root / "sub") ||
      !fs::is_regular_file(root / "a.txt") || fs::file_size(root / "a.txt") != 3)
    return 2;
  fs::rename(root / "a.txt", root / "c.txt");
  fs::remove(root / "c.txt");
  fs::create_directory(root / "x", ec);
  fs::remove_all(root);
  return files == 2 && names.size() == 2 ? 0 : 3;
}
