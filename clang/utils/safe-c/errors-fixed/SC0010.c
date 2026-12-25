// why: Destroying a pool frees all its blocks at once and looks at none of their fields. A borrow kept in a block could dangle without anyone noticing, so a field must point into the same pool, own its memory or be `_Static`.
struct node {
  int v;
  struct node *_In_pool _Nullable other;
  struct node *_In_pool _Nullable next;
};
