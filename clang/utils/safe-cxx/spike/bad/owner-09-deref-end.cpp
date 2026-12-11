// expect: a raw pointer from a [[gsl::Owner]] class's method
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): deref end.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); return *v.end(); }
