// expect: a [[gsl::Owner]] class with its own destructor or raw pointer storage, and a copy or move the compiler writes
// Red team 2 a19: An owner hiding its allocation in an integer gets a compiler-written copy: two frees.
// storage hidden in an integer: compiler-written copy frees twice
#include <cstdlib>
#include <cstdint>
class [[gsl::Owner(int)]] box {
  std::uintptr_t a_ = 0;
public:
  box() { init(); }
  __unsafe void init() { a_ = reinterpret_cast<std::uintptr_t>(std::malloc(4)); }
  __unsafe ~box() { std::free(reinterpret_cast<void *>(a_)); }
};
int main() { box a; box b = a; return 0; }
