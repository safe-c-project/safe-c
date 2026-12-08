// expect: taking the address of an object is not allowed in Safe C++
// errno is read or set, never kept as a pointer.
#include <cerrno>
int main() {
  int *p = &errno;
  return *p;
}
