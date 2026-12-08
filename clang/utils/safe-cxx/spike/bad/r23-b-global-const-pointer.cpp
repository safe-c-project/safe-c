// expect: library variable 'g_vptr'
// r23: a const pointer global still points at a vector any library function may resize.
#include <r23/lg.h>
int main() { int &r = (*g_vptr)[0]; g_vptr->resize(1000); return r; }
