// expect: indexing a C array or raw pointer
// Indexing the raw pointer from file_name() stays refused.
#include <source_location>
int main() {
  auto loc = std::source_location::current();
  return loc.file_name()[1000];
}
