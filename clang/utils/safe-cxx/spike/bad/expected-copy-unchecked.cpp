// expect: dereferencing 'q', which may hold an error here
// A copy of an unchecked std::expected is unchecked too.
#include <expected>
static std::expected<int, int> parse(int x) { if (x > 2) return x; return std::unexpected(x); }
int main(int argc, char **) { auto r = parse(argc); auto q = r; return *q; }
