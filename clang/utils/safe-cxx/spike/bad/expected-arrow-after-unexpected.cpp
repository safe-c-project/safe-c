// expect: dereferencing 'e', which may hold an error here
// Assigning std::unexpected makes the next -> refused until checked.
#include <expected>
struct P { int x = 0; };
int main(int argc, char **) {
  std::expected<P, int> e = P{};
  if (argc > 1) e = std::unexpected(argc);
  return e->x;
}
