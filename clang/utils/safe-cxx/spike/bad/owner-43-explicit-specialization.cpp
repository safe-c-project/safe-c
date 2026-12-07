// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): explicit specialization.
#include <ownvec.h>
template <> void ownvec<int>::clear() { }
int main() { ownvec<int> v; v.push_back(1); v.clear(); return 0; }
