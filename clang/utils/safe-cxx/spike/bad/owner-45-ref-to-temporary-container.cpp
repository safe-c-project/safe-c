// expect: temporary object does not live long enough
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): ref to temporary container.
#include <ownvec.h>
ownvec<int> make() { ownvec<int> v; v.push_back(3); return v; }
int main() { const int &r = make()[0]; return r; }
