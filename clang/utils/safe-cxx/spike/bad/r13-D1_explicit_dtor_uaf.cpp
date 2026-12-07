// expect: calling a destructor by hand
#include <cstdio>
#include <memory>
#include <string>
struct D {
  std::string s = std::string(100, 'a');
};
int main() {
  std::unique_ptr<std::string> keep;
  {
    D d;
    d.~D();                                         // frees d.s's buffer
    keep = std::make_unique<std::string>(100, 'k'); // reuses that buffer
  } // ~D runs again: frees keep's live buffer
  std::string x(100, 'x');     // reuses it once more
  printf("%c\n", keep->at(0)); // reads 'x' through keep: use after free
  keep.release();              // leak instead of a second double free
}
