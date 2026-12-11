// expect: library variable 'p'
// r23: the same static member named through an object.
#include <r23/lg.h>
int main() { Cfg c; int &r = (*c.p)[0]; c.p->resize(1000); return r; }
