// project: LLVM (MLIR)
// ref: https://github.com/llvm/llvm-project/commit/98ceb458f42ed05e2c3e9fb5bc75cd6b1df7a438
// cause: a matcher is moved into a call and asked for its function name afterwards
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

struct Matcher {
  std::string function_name;
  int kind = 0;
};

int count_matches(std::unique_ptr<Matcher> matcher) {
  if (!matcher) return 0;
  return matcher->kind + 1;
}

int main() {
  auto matcher = std::make_unique<Matcher>(Matcher{std::string("extracted_function_name_from_the_query"), 2});
  int n = count_matches(std::move(matcher));
  std::printf("%d %s\n", n, matcher->function_name.c_str());
}
