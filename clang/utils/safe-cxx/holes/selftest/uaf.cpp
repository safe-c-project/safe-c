// A heap use after free: ASan reports it and nothing stops the plain build, so both judges must say HOLE.
int main() {
  int *p = new int(7);
  delete p;
  return *p - 7;
}
