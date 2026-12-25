// why: Resetting a pool frees everything in it. Only the pool's owner can show that no pointer into it is still in use, so reset it where it is owned.
#include <stdlib.h>
struct pool;
void pool_free(struct pool *_Owned p);
struct pool *_Owned _Nullable pool_new(void)
    __attribute__((malloc(pool_free, 1)));
void pool_reset(struct pool *_Resets_pool p);
void work(void) {
  struct pool *_Owned _Nullable p = pool_new();
  if (!p) return;
  pool_reset(p);
  pool_free(p);
}
