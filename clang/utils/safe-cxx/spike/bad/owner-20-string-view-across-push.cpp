// expect: 'sv' points into 'v', which a later call may move or free before 'sv' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): string view across push.
#include <ownvec.h>
#include <string>
#include <string_view>
int main() { ownvec<std::string> v; v.push_back(std::string(40, 'a')); std::string_view sv = v[0]; for (int i = 0; i < 64; ++i) v.push_back("x"); return sv[30]; }
