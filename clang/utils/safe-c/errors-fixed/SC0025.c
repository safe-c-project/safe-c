// why: `_Guarded_by` says that `count` may be used only while `lock` is held. Take the lock around the access.
#include <mutex.h>
static struct mutex lock = MUTEX_INIT;
static int count _Guarded_by(&lock);
static void f(void) {
  mutex_lock(&lock);
  count++;
  mutex_unlock(&lock);
}
