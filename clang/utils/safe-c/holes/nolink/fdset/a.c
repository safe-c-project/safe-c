//FLAGS: -DFD_SETSIZE=8192
#include <sys/select.h>
void mark(fd_set *s) { for (int i = 0; i < 256; i++) s->fds_bits[i] = -1; }
