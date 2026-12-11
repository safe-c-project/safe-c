// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): pop back ref.
#include <ownvec.h>
#include <string>
int main() { ownvec<std::string> v; v.push_back(std::string(40, 'a')); std::string &r = v.back(); v.pop_back(); return int(r.size()); }
