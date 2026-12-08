// expect: signal other than the statement signal(SIGPIPE, SIG_IGN) is not allowed
// The old handler signal returns may be SIG_DFL (null): calling it jumps to 0.
#include <signal.h>
int main() {
  auto old = signal(SIGPIPE, SIG_IGN);
  old(SIGPIPE);
  return 0;
}
