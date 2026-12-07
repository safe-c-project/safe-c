// expect: a mutable global or static variable
// An extern mutable std::string.
#include <string>
extern std::string g_name;
int main() { g_name += "x"; return static_cast<int>(g_name.size()); }
