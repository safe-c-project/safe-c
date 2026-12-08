#include <thread>
int g;
int main() {
  std::jthread t([] { g = g + 1; });
  g = g + 2;
  return 0;
}
