typedef struct { long fds_bits[16]; } fd_set;
int select(int, fd_set *, fd_set *, fd_set *, void *);
