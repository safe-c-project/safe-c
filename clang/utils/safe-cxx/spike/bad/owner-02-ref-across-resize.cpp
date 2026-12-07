// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): ref across resize.
#include <ownvec.h>
int main() { ownvec<int> v; v.push_back(1); int &r = v.front(); v.resize(100); return r; }
