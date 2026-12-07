// expect: '#pragma clang diagnostic' may not lower a diagnostic in Safe C++
// Ask 03/07 hostile: -Weverything stays locked.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic ignored "-Weverything"
int main() { return 0; }
