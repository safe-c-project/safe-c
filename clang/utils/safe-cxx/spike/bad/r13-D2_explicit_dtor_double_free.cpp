// expect: calling a destructor by hand
#include <cstdio>
#include <string>
struct D {
  std::string s = std::string(100, 'a');
};
int main() {
  D d;
  d.~D();
  printf("x\n");
}
