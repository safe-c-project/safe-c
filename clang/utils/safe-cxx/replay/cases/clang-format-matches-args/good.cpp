// project: LLVM (Clang)
// ref: https://github.com/llvm/llvm-project/commit/85eb7259d9e1ab57e9fac248096d73505a60c072
// fix: name the array
#include <array>
#include <cstdio>
#include <span>

class FormatChecker {
public:
  FormatChecker(std::span<const int> args, int first) : args_(args), first_(first) {}
  int diagnose() const {
    int sum = first_;
    for (int a : args_) sum += a;
    return sum;
  }

private:
  std::span<const int> args_;
  int first_ = 0;
};

int main() {
  std::array<int, 4> args{10, 20, 30, 40};
  FormatChecker checker(args, 1);
  std::printf("%d\n", checker.diagnose());
}
