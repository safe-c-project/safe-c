// expect: stack memory associated with local variable 'v' is returned
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): return ref of local.
#include <ownvec.h>
int &f() { ownvec<int> v; v.push_back(1); return v[0]; }
int main() { return f(); }
