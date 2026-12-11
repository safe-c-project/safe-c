// expect: a library variable that is not a constant
// r22: an unmarked inline global vector in a system header: a reference into it dangles after a resize.
#include <vector>
#include <r22/mc.h>
void grow() { g_vec.resize(1000); }
int main() { int &r = g_vec[0]; grow(); return r; }
