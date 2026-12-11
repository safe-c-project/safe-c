// expect: ios_base::iword and pword
#include <sstream>
#include <cstdio>
int main() {
  std::ostringstream os;
  os.pword(0) = nullptr;
  os.pword(-1) = nullptr;
  std::printf("done\n");
}
