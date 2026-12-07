const int &pick(const int &a, const int &b [[clang::lifetimebound]]) {
  return b;
}
