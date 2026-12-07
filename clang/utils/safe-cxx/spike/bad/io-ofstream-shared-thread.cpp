// expect: a thread given something it does not own
// Two threads write one ofstream: its buffer is not locked.
#include <fstream>
#include <thread>
int main() {
  std::ofstream out("/tmp/safecxx-shared.txt");
  std::jthread t([&out] { out << 1; });
  out << 2;
  return 0;
}
