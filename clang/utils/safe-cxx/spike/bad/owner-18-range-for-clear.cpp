// expect: 's' points into 'v', which a later call may move or free before 's' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): range for clear.
#include <ownvec.h>
#include <string>
int main() { ownvec<std::string> v; v.push_back(std::string(40, 'q')); v.push_back("b"); size_t n = 0; for (std::string &s : v) { v.clear(); n += s.size(); } return int(n); }
