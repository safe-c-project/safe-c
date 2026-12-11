// expect: std::ios::sync_with_stdio
// std::cin use that touches its shared settings.
#include <iostream>
#include <string>

int main() {
  std::ios::sync_with_stdio(false); // ends the no-race promise
}
