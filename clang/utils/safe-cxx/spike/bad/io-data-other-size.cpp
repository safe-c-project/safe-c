// expect: raw pointer passed to 'read' is not allowed in Safe C++
// data() of one buffer with size() of another.
#include <unistd.h>
#include <string>
int main() {
  std::string small(2, ' '), big(100, ' ');
  return (int)read(0, small.data(), big.size());
}
