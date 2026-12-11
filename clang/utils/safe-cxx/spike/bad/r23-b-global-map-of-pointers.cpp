// expect: library variable 'g_map'
// r23: a raw pointer inside a std container's template argument.
#include <r23/lg.h>
int main() { int &r = (*g_map.at(0))[0]; g_map.at(0)->resize(1000); return r; }
