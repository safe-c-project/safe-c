// expect: a raw pointer from a [[gsl::Owner]] class's method
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): deref find miss.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); return *v.find(5); }
