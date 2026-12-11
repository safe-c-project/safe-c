// expect: passing a reference, view or iterator variable to be changed
#include <cstdio>
#include <iterator>
#include <ranges>
#include <string>
int main() {
  std::string v(40, 'a');
  auto it = v.begin();
  {
    std::string w(40, 'b');
    std::ranges::advance(it, w.begin());
  }
  printf("%c\n", *it);
}
