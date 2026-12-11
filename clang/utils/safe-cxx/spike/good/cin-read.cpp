// Reading std::cin: std::getline and >> into a number touch none of the
// stream's shared settings, and the standard promises they do not race.
#include <cstdio>
#include <iostream>
#include <string>
#include <thread>

int main() {
  std::string line;
  int n = 0, a = 0;
  double d = 0;
  if (std::getline(std::cin, line)) n++;
  if (std::cin >> a >> d) n++;
  if (!std::cin || std::cin.eof()) n++;
  std::jthread t([] {
    std::string s;
    while (std::getline(std::cin, s)) {}
  });
  std::printf("%d\n", n);
}
