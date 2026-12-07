// expect: '#pragma clang diagnostic' may not lower a diagnostic in Safe C++
// Ask 03/07 hostile: push/pop around the lowering does not reach a later group.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdangling"
#pragma clang diagnostic pop
#pragma clang diagnostic ignored "-Wuninitialized"
int main() {
  int x;
  return x;
}
