// project: LLVM (TableGen)
// ref: https://github.com/llvm/llvm-project/commit/e23c053d25fa693aca3f3695b1b2af76ac310b84
// fix: read through the list that owns it now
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
    std::printf("could not merge %s\n", m->name.c_str());
    equal.push_back(std::exchange(m, std::make_unique<Matcher>()));
  }
  std::printf("%zu\n", equal.size());
}
