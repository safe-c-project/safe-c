// expect: a raw pointer from a [[gsl::Owner]] class's method
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): deref begin empty.
#include <ownvec.h>
int main() { ownvec<int> v; return *v.begin(); }
