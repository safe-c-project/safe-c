// expect: library variable 'p'
// r23: a const pointer static data member, named through the class.
#include <r23/lg.h>
int main() { int &r = (*Cfg::p)[0]; Cfg::p->resize(1000); return r; }
