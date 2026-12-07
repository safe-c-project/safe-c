// expect: stack memory associated with parameter 'v' is returned
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): return ref of by value param.
#include <ownvec.h>
int &f(ownvec<int> v) { return v[0]; }
int main() { ownvec<int> v; v.push_back(1); return f(v); }
