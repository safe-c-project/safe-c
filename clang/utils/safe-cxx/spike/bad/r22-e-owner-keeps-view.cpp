// expect: a method of a [[gsl::Owner]] class that takes a view or pointer
// r22: an owner class keeps a string_view of a temporary.
#include <string>
#include <r22/mf.h>
int main() {
  Cache c;
  c.remember(std::string(100, 'k'));
  return c.first();
}
