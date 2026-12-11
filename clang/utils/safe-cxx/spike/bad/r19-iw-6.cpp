// expect: ios_base::iword and pword
#include <sstream>
#include <cstdio>
int main() {
  std::stringstream ss;
  ss.iword(-1) = 5;
  std::printf("done\n");
}
