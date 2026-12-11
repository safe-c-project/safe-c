// clangd smoke test (safe-c.yml): clangd must report this Safe C error, an
// unannotated pointer indexed past its one element.
int sum(int *v, int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += v[i];
  return s;
}
