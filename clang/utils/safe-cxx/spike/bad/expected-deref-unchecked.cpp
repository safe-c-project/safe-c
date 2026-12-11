// expect: dereferencing 'r', which may hold an error here
// A std::expected from a call may hold an error: *r before a check is refused (as for std::optional).
#include <expected>
static std::expected<int, int> parse(int x) { if (x > 2) return x; return std::unexpected(x); }
int main(int argc, char **) { auto r = parse(argc); return *r; }
