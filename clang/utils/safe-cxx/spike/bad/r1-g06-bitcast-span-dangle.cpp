// expect: a field without a default value ('a')
#include <bit>
#include <span>
#include <vector>
struct P {
  unsigned long a, b;
};
int main() {
  P p;
  {
    std::vector<int> v{1, 2, 3};
    p = std::bit_cast<P>(std::span<int>(v));
  }
  std::span<int> s = std::bit_cast<std::span<int>>(p);
  return s[1];
}
