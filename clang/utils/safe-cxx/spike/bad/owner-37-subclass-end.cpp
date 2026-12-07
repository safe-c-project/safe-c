// expect: a raw pointer from a [[gsl::Owner]] class's method
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): subclass end.
#include <ownvec.h>
struct mine : ownvec<int> { int last() { return *end(); } };
int main() { mine m; m.push_back(1); return m.last(); }
