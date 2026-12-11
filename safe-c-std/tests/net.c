// Build from the repo root: build.noindex/bin/clang -fsafe-c -isysroot $(xcrun --show-sdk-path) safe-c-std/tests/net.c -o /tmp/net
/* A connection to ourselves, over IPv4 and IPv6: what one side sends, the
   other receives. */
#include "../net.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static int roundtrip(const char *__null_terminated host) {
  int s = net_listen(host, 0);
  if (s < 0)
    return -1;
  int port = net_port(s);
  CHECK(port > 0);
  int c = net_connect(host, port);
  CHECK(c >= 0);
  int a = net_accept(s);
  CHECK(a >= 0);
  CHECK(net_send(c, "ping", 4) == 0);
  char buf[16];
  long n = net_recv(a, buf, sizeof buf);
  CHECK(n == 4);
  CHECK(memcmp(buf, "ping", 4) == 0);
  net_close(c);
  CHECK(net_recv(a, buf, sizeof buf) == 0);
  net_close(a);
  net_close(s);
  return 0;
}

int main(void) {
  CHECK(roundtrip("127.0.0.1") == 0);
  /* A machine may have no IPv6: then listening on ::1 fails, which is fine. */
  (void)roundtrip("::1");
  CHECK(net_listen("not an address", 0) == -1);
  CHECK(net_systemd() == -1);
  return 0;
}
