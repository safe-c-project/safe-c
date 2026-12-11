// expect: a raw pointer from a [[gsl::Owner]] class's method
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): data past size.
#include <ownvec.h>
int main() { ownvec<int> v; v.reserve(4); v.push_back(1); int *p = v.data(); return p[3]; }
