// All four copy and move members declared (two written, two deleted): accepted.
class __unsafe Box {
  int* d;
public:
  __unsafe Box() : d(new int(7)) {}
  __unsafe Box(const Box& o) : d(new int(*o.d)) {}
  __unsafe Box& operator=(const Box& o) { *d = *o.d; return *this; }
  Box(Box&&) = delete;
  Box& operator=(Box&&) = delete;
  __unsafe ~Box() { delete d; }
};
int main() { Box a; Box b = a; return 0; }
