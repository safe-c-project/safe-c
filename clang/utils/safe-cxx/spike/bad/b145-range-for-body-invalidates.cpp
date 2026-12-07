// expect: this points into 'a', which a later call may move or free before this is used
// A non-const call in the loop body still invalidates the loop's iterators.
struct arr {
  int data[4] = {};
  __unsafe int *begin() [[clang::lifetimebound]] { return data; }
  __unsafe int *end() [[clang::lifetimebound]] { return data + 4; }
  __unsafe void grow() {}
};
int sum(arr &a) {
  int s = 0;
  for (int x : a) {
    s += x;
    a.grow();
  }
  return s;
}
