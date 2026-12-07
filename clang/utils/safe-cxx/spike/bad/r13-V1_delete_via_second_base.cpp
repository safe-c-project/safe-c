// expect: a unique_ptr to a base class without a virtual destructor
#include <cstdio>
#include <memory>
#include <vector>
struct A {
  long a = 1;
  long b = 2;
};
struct B {
  long x = 3;
  long y = 4;
};
struct D : A, B {
  long more = 5;
  long pad = 6;
};
int main() {
  std::vector<std::unique_ptr<B>> v;
  v.push_back(std::make_unique<D>()); // converts D* to B*, 16 bytes into the
                                      // block; B has no virtual destructor
  printf("%ld\n", v[0]->x);
  v.clear(); // frees the B* address, which malloc never returned
  printf("done\n");
}
