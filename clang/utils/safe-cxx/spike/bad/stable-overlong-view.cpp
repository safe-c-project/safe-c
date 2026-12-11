// expect: raw pointer passed to unchecked library function 'basic_string_view'; pass the literal as std::string_view
// A constexpr string_view whose length overruns its literal.
#include <string_view>
#include <cstdio>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* ranges() const { return r; }
};
constexpr std::string_view sv("ab", 100);
int main() { std::printf("%c\n", sv[50]); }
