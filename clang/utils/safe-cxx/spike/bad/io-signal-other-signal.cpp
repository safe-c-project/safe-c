// expect: signal other than the statement signal(SIGPIPE, SIG_IGN) is not allowed
// Only SIGPIPE may be ignored.
#include <signal.h>
int main() {
  signal(SIGINT, SIG_IGN);
  return 0;
}
