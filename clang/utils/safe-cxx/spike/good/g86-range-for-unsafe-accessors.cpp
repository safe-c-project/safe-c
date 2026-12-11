// Range-for over a non-const container whose begin()/end() are __unsafe
// (libhatchet's hxarray shape).
struct arr {
  int data[4] = {};
  __unsafe int *begin() [[clang::lifetimebound]] { return data; }
  __unsafe int *end() [[clang::lifetimebound]] { return data + 4; }
};
int sum(arr &a) {
  int s = 0;
  for (int x : a)
    s += x;
  for (int &x : a)
    x = 1;
  return s;
}
