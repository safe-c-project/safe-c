#include "h.h"
std::string_view first_word(std::string_view s) {
  return s.substr(0, s.find(' '));
}
extern const int limit = 4;
int helper() { return twice(limit); }
