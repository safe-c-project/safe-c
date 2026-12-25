// why: A signal can arrive in the middle of `printf` or `malloc`, while their locks are held. In a handler, call only `write` and `_exit`.
#include <signal.h>
#include <unistd.h>
static void on(int s) {
  (void)s;
  (void)!write(1, "caught\n", 7);
}
int main(void) {
  (void)signal(SIGINT, on);
  return 0;
}
