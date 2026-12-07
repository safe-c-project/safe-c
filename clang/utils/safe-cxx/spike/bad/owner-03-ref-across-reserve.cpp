// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): ref across reserve.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); const int &r = v[0]; v.reserve(100); return r; }
