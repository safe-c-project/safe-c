// expect: a raw pointer, view, mutable or union field of an __unsafe class in a checked member
// A field marked __unsafe is the class's own business, as a raw pointer
// field is: here only the __unsafe members keep len_ within buf_, so a
// checked member may not change it.
class __unsafe Buf {
 public:
  void Grow() { len_ = 64; }
  __unsafe char At(int i) const { return i < len_ ? buf_[i] : 0; }

 private:
  __unsafe char buf_[8] = {};
  __unsafe int len_ = 8;
};
int main() {
  Buf b;
  b.Grow();
  volatile int i = 40;
  return b.At(i);
}
