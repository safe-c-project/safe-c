// expect: returning a class that holds a reference, pointer, view or iterator
#include <bitset>
std::bitset<8>::reference get() {
  std::bitset<8> b;
  b.set(0);
  return b[0];
}
int main() {
  auto r = get();
  bool x = r;
  return x;
}
