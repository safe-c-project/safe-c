int sum(const char *__counted_by(-n) p, int n) {
  int s = 0;
  for (int i = 0; i < -n; i++) s += p[i];
  return s;
}
