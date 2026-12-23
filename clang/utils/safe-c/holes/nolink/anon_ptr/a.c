#define N 1
#include "h.h"
static const __typeof__(*((struct outer *)0)->p) one = {{1}};
int main(void) { struct outer o = {&one}; return last(&o) != 0; }
