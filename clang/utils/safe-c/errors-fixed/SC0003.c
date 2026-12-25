// why: C may evaluate `drop(b)` before or after `b->p`, and `drop` frees `b`. Separate statements run in the order you write them.
struct box {
  int *_Static __counted_by(4) p;
};
int drop(struct box *_Owned b);
int f(struct box *_Owned b) {
  int first = b->p[0];
  return first + drop(b);
}
