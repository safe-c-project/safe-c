// project: LLVM (TableGen)
// ref: https://github.com/llvm/llvm-project/commit/e23c053d25fa693aca3f3695b1b2af76ac310b84
// cause: a unique_ptr is moved into another list and then dereferenced for a debug print
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Matcher {
  std::string name;
};

int main() {
  std::vector<std::unique_ptr<Matcher>> matchers, equal;
  matchers.push_back(std::make_unique<Matcher>(Matcher{std::string("check-type-of-operand-0")}));
  matchers.push_back(std::make_unique<Matcher>(Matcher{std::string("check-type-of-operand-1")}));
  for (std::unique_ptr<Matcher> &m : matchers) {
    equal.push_back(std::move(m));
    std::printf("could not merge %s\n", m->name.c_str());
  }
  std::printf("%zu\n", equal.size());
}
