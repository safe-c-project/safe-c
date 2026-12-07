#include "h.h"
int helper();
int main() {
  std::string_view w = first_word("hello world");
  return (w.size() == 5 && helper() == 8 && twice(1) == 2) ? 0 : 1;
}
