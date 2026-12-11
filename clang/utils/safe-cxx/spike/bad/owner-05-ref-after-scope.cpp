// expect: local variable 'v' does not live long enough
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): ref after scope.
#include <ownvec.h>
int main() { int s = 0; const int *keep = nullptr; { ownvec<int> v; v.push_back(7); const int &r = v[0]; keep = &r; } return *keep + s; }
