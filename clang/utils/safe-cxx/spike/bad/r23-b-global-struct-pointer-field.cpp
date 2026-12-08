// expect: library variable 'g_holder'
// r23: a const struct global whose field is a raw pointer.
#include <r23/lg.h>
int main() { int &r = (*g_holder.p)[0]; g_holder.p->resize(1000); return r; }
