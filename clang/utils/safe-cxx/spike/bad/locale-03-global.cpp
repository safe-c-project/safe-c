// expect: 'global' is not allowed in Safe C++; it is not on the Safe C++ library list
// locale::global changes the default locale that every thread's new locales
// and streams copy, with no lock the checker can see. It stays refused. This
// is a data race in the making, not a memory error a sanitizer shows here.
#include <locale>
int main() {
  std::locale::global(std::locale::classic());
  return 0;
}
