// why: If another thread takes the two locks in the other order, each waits for the lock the other holds, forever. This is a deadlock.
#include <mutex.h>
static struct mutex accounts = MUTEX_INIT;
static struct mutex log_lock _Acquired_after(accounts) = MUTEX_INIT;
static void transfer(void) {
  mutex_lock(&accounts);
  mutex_lock(&log_lock);
  mutex_unlock(&log_lock);
  mutex_unlock(&accounts);
}
int main(void) { transfer(); return 0; }
