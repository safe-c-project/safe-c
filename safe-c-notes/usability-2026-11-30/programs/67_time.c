/* Format a fixed timestamp, and add days to a date. */
#include <stdio.h>
#include <string.h>
#include <time.h>

static int format_utc(time_t t, char *__counted_by(cap) out, size_t cap) {
  struct tm tm = {0};
  if (!gmtime_r(&t, &tm))
    return 0;
  return strftime(out, cap, "%Y-%m-%d %H:%M:%S", &tm) > 0;
}

int main(void) {
  time_t t = 1700000000; /* 2023-11-14 22:13:20 UTC */
  char a[32], b[32];
  int ok = format_utc(t, a, sizeof a) && format_utc(t + 30 * 86400, b, sizeof b);
  printf("%s | %s\n", a, b);
  return ok && strcmp(a, "2023-11-14 22:13:20") == 0 && strcmp(b, "2023-12-14 22:13:20") == 0 ? 0 : 1;
}
