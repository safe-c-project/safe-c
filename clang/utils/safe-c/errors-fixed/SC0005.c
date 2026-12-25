// why: A plain pointer only borrows. If this function freed the memory, the owner would free it again. `_Owned` on the parameter says that the caller hands the memory over.
#include <stdlib.h>
void f(int *_Owned _Nullable p) {
  free(p);
}
