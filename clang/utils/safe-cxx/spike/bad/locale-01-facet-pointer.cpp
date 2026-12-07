// expect: a raw pointer handed to std::locale
// A locale built from a facet pointer deletes the facet when its last copy
// goes: here a facet on the stack.
#include <locale>
struct Punct : std::numpunct<char> {};
int main() {
  Punct f;
  {
    std::locale l(std::locale::classic(), &f);
  }
  return 0;
}
