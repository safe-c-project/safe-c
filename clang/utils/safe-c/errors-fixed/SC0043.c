// why: The compiler allows a library function only if it knows what the function touches. `strtok` writes into your string and remembers it between calls. `strcspn` only reads.
#include <string.h>
size_t f(const char *s) {
  return strcspn(s, ",");
}
