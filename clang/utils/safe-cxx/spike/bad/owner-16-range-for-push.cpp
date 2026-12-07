// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): range for push.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); for (int x : v) v.push_back(x); return int(v.size()); }
