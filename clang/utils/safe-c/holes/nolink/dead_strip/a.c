int sum(const int *__counted_by(40) p) {
  int s = 0;
  for (int i = 0; i < 40; i++) s += p[i];
  return s;
}
