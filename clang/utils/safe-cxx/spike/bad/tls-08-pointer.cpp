// expect: a static or global that holds a reference, pointer, view or iterator
// A thread_local pointer keeps the address of a local after it is gone.
thread_local const int *p = nullptr;
void keep(const int &r) { p = &r; }
int main() {
  {
    int local = 5;
    keep(local);
  }
  return *p;
}
