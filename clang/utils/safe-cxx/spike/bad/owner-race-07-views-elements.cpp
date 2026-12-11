// expect: a thread given something it does not own
// Checked code misusing a trusted [[gsl::Owner]] container (include/ownvec.h): views elements.
#include <ownvec.h>
#include <string>
#include <string_view>
#include <thread>
int main() { ownvec<std::string> v; v.push_back(std::string(40, 'a')); std::string_view sv = v[0]; { std::jthread t([sv] { (void)sv.size(); }); v[0] += "more"; } return 0; }
