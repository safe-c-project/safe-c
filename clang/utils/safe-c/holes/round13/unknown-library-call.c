// expect: SC0043
// Two threads in here free one list twice. The call shows no pointer, so only
// a list of reviewed library functions tells it from getpid().
#include <netinet/in.h>
#include <resolv.h>
int main(void) {
  res_buildprotolist();
  res_destroyprotolist();
  return 0;
}
