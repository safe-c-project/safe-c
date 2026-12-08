// expect: fcntl other than fcntl(fd, F_GETFL) and fcntl(fd, F_SETFL, flags) is not allowed
// Only the flag commands are listed; F_DUPFD makes a new descriptor.
#include <fcntl.h>
int main() { return fcntl(0, F_DUPFD, 10); }
