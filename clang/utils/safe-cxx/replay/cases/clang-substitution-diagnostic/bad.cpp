// project: LLVM (Clang)
// ref: https://github.com/llvm/llvm-project/commit/55c8fd9e0b3ab1d2bb7ca4a7db7d6cf2aa83e5db
// cause: a pair of location and view is built from a string local to the reader
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>

struct Record {
  std::string text;
  std::string read_string() const { return text; }
};

using SubstitutionDiagnostic = std::pair<int, std::string_view>;

SubstitutionDiagnostic read_diagnostic(const Record &record) {
  std::string message = record.read_string();
  return SubstitutionDiagnostic(17, message);
}

int main() {
  Record r{std::string("constraints not satisfied for class template 'S'")};
  SubstitutionDiagnostic d = read_diagnostic(r);
  std::size_t spaces = 0;
  for (char c : d.second)
    if (c == ' ') ++spaces;
  std::printf("%d %zu\n", d.first, spaces);
}
