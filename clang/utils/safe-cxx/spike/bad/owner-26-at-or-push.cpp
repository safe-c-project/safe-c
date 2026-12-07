// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): at or push.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); int &a = v[0]; v.at_or_push(100) = 2; return a; }
