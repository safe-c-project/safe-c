// expect: temporary object does not live long enough
// use_facet returns a reference into the locale: once the last copy of the
// locale is gone, so is its facet.
#include <locale>
int main() {
  const std::ctype<char>& ct = std::use_facet<std::ctype<char>>(
      std::locale(std::locale::classic(), new std::ctype<char>));
  return ct.toupper('a');
}
