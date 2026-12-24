// expect: SC0043
#include <stdio.h>
#include <unistd.h>
#include "net.h"
int main(void) {
  struct { struct sockaddr a; int after[4]; } x = {0};
  int s = socket(AF_INET6, SOCK_DGRAM, 0), c = socket(AF_INET6, SOCK_DGRAM, 0);
  struct net_addr_ a;
  if (net_parse_("::1", 0, &a) || net_bind_(s, &a)) return 1;
  if (net_parse_("::1", net_port(s), &a) || net_connect_(c, &a)) return 2;
  send(c, "x", 1, 0);
  char b[4];
  socklen_t len = 28;
  long n = recvfrom(s, b, sizeof b, 0, &x.a, &len);
  printf("%ld %u %x\n", n, len, x.after[1]);
  close(s); close(c);
  return 0;
}
