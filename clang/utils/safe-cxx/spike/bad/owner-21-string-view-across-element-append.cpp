// expect: 'sv' points into 'v', which a later call may move or free before 'sv' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): string view across element append.
#include <ownvec.h>
#include <string>
#include <string_view>
int main() { ownvec<std::string> v; v.push_back(std::string(40, 'a')); std::string_view sv = v.front(); v[0] += std::string(400, 'b'); return sv[30]; }
