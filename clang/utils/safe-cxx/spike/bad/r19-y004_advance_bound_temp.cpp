// expect: passing a reference, view or iterator variable to be changed
#include <cstdio>
#include <iterator>
#include <ranges>
#include <string>
std::string mk() { return std::string(40, 'm'); }
int main() {
  std::string v(40, 'a');
  auto it = v.begin();
  std::ranges::advance(it, mk().begin());
  printf("%c\n", *it);
}
