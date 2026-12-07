// expect: a raw pointer handed to std::span
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): span from element.
#include <ownvec.h>
#include <span>
int main() { ownvec<int> v; v.push_back(1); std::span<int> s(&v[0], 1); for (int i = 0; i < 64; ++i) v.push_back(i); return s[0]; }
