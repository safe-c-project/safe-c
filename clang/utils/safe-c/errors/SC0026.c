#include <mutex.h>
static struct mutex lock = MUTEX_INIT;
static void f(void) {
  mutex_unlock(&lock);
}
