// expect: a mutable global or static variable
// A plain mutable static written by two threads races.
#include <thread>
static int counter = 0;
void bump() {
  for (int i = 0; i < 1000; ++i)
    counter = counter + 1;
}
int main() {
  std::jthread a(bump), b(bump);
  return 0;
}
