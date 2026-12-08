// expect: signal other than the statement signal(SIGPIPE, SIG_IGN) is not allowed
// A handler of our own would run in the middle of any code.
#include <signal.h>
void on_pipe(int) {}
int main() {
  signal(SIGPIPE, on_pipe);
  return 0;
}
