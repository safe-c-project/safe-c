// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): ref across clear.
#include <ownvec.h>
#include <string>
int main() { ownvec<std::string> v; v.push_back(std::string(100, 'x')); std::string &r = v[0]; v.clear(); return int(r.size()); }
