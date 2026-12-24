// expect: SC0043
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"
int main(void) {
  struct { struct sockaddr a; int after[60]; } x = {0};
  int s = net_listen("::1", 0);
  int c = net_connect("::1", net_port(s));
  socklen_t len = 200;
  int k = accept(s, &x.a, &len);
  printf("%d %u %x %x\n", k >= 0, len, x.after[0], x.after[1]);
  close(k); close(c); close(s);
  return 0;
}
