// expect: SC0043
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
int main(void) {
  int fd = open("/tmp/safec_open_mode", O_CREAT | O_WRONLY | O_TRUNC);
  printf("%d\n", fd);
  close(fd);
  unlink("/tmp/safec_open_mode");
  return 0;
}
