// expect: 'get' is not allowed in Safe C++
// r22: an unmarked global function in a system header was vouched for by scope alone, and 'get' is a listed name.
#include <vector>
#include <r22/mb.h>
int main() { std::vector<int> v(4); return *get(v); }
