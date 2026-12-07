// expect: 'sv' points into 's', which a later call may move or free before 'sv' is used
// The result of a named lambda is a view into a captured string; appending frees it.
#include <string>
#include <string_view>
int main() { std::string s(40, 'x'); auto f = [&] { return std::string_view(s); }; std::string_view sv = f(); s.append(1000, 'y'); return sv[0]; }
