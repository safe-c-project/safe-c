// Reaching __builtin_unreachable traps, as Rust's unreachable! panics.
#include <cstdio>
int pick(int k) {
  switch (k) {
  case 0: return 10;
  case 1: return 20;
  }
  __builtin_unreachable();
}
int main(int argc, char **) { std::printf("%d\n", pick(argc + 5)); }
