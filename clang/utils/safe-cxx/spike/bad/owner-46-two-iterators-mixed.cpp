// expect: a raw pointer from a [[gsl::Owner]] class's method
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): two iterators mixed.
#include <ownvec.h>
int main() { ownvec<int> a, b; a.push_back(1); b.push_back(2); int s = 0; for (int *p = a.begin(); p != b.end(); ++p) s += *p; return s; }
