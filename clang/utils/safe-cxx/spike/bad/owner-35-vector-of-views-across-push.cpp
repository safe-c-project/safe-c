// expect: 'out' points into 'v', which a later call may move or free before 'out' is used
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): vector of views across push.
#include <ownvec.h>
#include <string>
#include <string_view>
#include <vector>
int main() { ownvec<std::string> v; v.push_back(std::string(40, 'a')); std::vector<std::string_view> out; for (const std::string &s : v) out.push_back(s); for (int i = 0; i < 64; ++i) v.push_back("x"); return out[0][30]; }
