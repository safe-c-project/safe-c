// expect: library variable 'g_vecp'
// r23: iterating a vector the global points at while growing it.
#include <r23/lg.h>
int main() { int s = 0; for (int x : *g_vecp[0]) { g_vecp[0]->push_back(x); s += x; } return s; }
