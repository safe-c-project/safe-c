// expect: 'operator~' is not allowed in Safe C++
// r22: an unmarked global operator in a system header was allowed as an operator.
#include <vector>
#include <r22/mb2.h>
int main() { std::vector<int> v(4); return *~v; }
