// why: Unlocking a mutex that you don't hold is undefined, and can let two threads into the same section.
#include <mutex.h>
static struct mutex lock = MUTEX_INIT;
static void f(void) {
  mutex_lock(&lock);
  mutex_unlock(&lock);
}
