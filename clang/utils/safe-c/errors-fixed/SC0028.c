// why: Copying the whole struct reads and writes `n` without its atomic operations, so another thread can see half a change. Copy the member atomically.
struct s {
  _Atomic int n;
};
void f(struct s *a, struct s *b) {
  a->n = b->n;
}
