// expect: a mutable global or static variable
// An extern mutable global, written by two threads: a data race.
#include <thread>
extern int g_count;
void Bump() { g_count = g_count + 1; }
int main() {
  {
    std::jthread a(Bump);
    std::jthread b(Bump);
  }
  return g_count;
}
