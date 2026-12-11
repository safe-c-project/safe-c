// expect: a mutable global or static variable
// An extern declaration inside a function.
int main() {
  extern int g_count;
  g_count = g_count + 1;
  return g_count;
}
