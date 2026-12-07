// expect: a mutable global or static variable
// An extern mutable std::array.
#include <array>
extern std::array<int, 4> g_table;
int main() { g_table[0] = 1; return g_table[0]; }
