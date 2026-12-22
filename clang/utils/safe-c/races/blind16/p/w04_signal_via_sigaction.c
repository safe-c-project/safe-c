#include <stdlib.h>
#include <signal.h>
#include <string.h>
struct mutex_dummy { int a; };
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
static void h(int s) { mutex_lock(&l); x++; mutex_unlock(&l); }
int main(void) { struct sigaction sa = {0}; memset(&sa, 0, sizeof sa); sa.sa_handler = h; sigaction(SIGUSR1, &sa, NULL); raise(SIGUSR1); return 0; }
