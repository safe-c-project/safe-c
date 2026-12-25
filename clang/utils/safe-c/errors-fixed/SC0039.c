// why: In a packed struct, `n` can start at an odd address, and reading an `int` there crashes on some machines. Copy the value out.
struct __attribute__((packed)) s {
  char c;
  int n;
};
int f(struct s *s) {
  return s->n;
}
