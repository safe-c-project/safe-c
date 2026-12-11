// expect: std::cin other than std::getline or >> into a number
// std::cin use that touches its shared settings.
#include <iostream>
#include <string>

int main() {
  std::istream &r = std::cin; // a second name the checker would not follow
  std::string s;
  std::getline(r, s);
}
