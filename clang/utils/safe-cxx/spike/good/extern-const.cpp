// Extern constants and the system header's globals stay allowed.
#include <cerrno>
#include <cstdio>
#include <string>
extern const int g_limit;
extern const std::string g_label;
struct Limits { static const int max; static constexpr int min = 0; };
int main() {
  return g_limit + static_cast<int>(g_label.size()) + Limits::max + Limits::min + (stderr != nullptr);
}
