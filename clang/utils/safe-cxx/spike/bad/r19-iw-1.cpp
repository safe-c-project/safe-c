// expect: ios_base::iword and pword
#include <sstream>
#include <cstdio>
int main() {
  std::ostringstream os;
  os.iword(0) = 1;
  os.iword(-1) = 5;
  std::printf("%ld\n", os.iword(0));
}
