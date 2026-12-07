// std::expected: *e after if (e), an early return, has_value(); value() and value_or() need no check.
#include <expected>
static std::expected<int, int> parse(int x) { if (x > 2) return x; return std::unexpected(x); }
int main(int argc, char **) {
  int t = 0;
  auto a = parse(argc + 3);
  if (a) t += *a;
  auto b = parse(argc + 4);
  if (!b) return 1;
  t += *b;
  auto c = parse(argc + 5);
  if (!c.has_value()) return 1;
  auto d = c;
  t += *d;
  t += parse(argc + 6).value();
  t += parse(argc).value_or(0);
  std::expected<int, int> e = 5;
  t += *e;
  return t > 0 ? 0 : 1;
}
