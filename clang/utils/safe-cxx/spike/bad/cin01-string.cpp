// expect: std::cin other than std::getline or >> into a number
// std::cin use that touches its shared settings.
#include <iostream>
#include <string>

int main() {
  std::string s;
  std::cin >> s; // resets the shared width
}
