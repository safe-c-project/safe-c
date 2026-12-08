// expect: a library function that returns a reference or view tied to no argument
// r22: an __unsafe function returns a reference to its function-local static.
#include <vector>
#include <r22/mc2.h>
int main() { int &r = registry()[0]; registry().resize(1000); return r; }
