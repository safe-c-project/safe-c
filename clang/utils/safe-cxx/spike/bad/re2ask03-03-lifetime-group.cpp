// expect: '#pragma clang diagnostic' may not lower a diagnostic in Safe C++
// Ask 03/07 hostile: the borrow checker's own group stays locked.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic ignored "-Wlifetime-safety-return-stack-addr"
int main() { return 0; }
