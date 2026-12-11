// An explicit specialization marked __unsafe itself is unchecked, and a later
// definition of an __unsafe declaration is too.
#include <cstring>
template <class T> __unsafe int Bits(T x) { return (int)x; }
template <> __unsafe int Bits<float>(float x) {
  int r;
  std::memcpy(&r, &x, sizeof r);
  return r;
}
__unsafe int Twice(int x);
int Twice(int x) { return x * 2; }
int main() { return Bits(1.0) + Bits(1.0f) + Twice(2) > 0 ? 0 : 1; }
