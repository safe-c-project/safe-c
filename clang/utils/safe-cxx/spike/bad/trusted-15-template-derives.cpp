// expect: an __unsafe class with a raw pointer field and its own destructor that does not declare its move constructor, move assignment
// A template instantiated with an __unsafe class follows the same rules: a
// checked class made from it may not derive from it.
class __unsafe Base {
 public:
  Base() { Alloc(); }
  Base(const Base&) = delete;
  Base& operator=(const Base&) = delete;
  ~Base() { Free(); }
  void Reset() { Free(); }

 protected:
  int* p_ = nullptr;

 private:
  __unsafe void Alloc() { p_ = new int(5); }
  __unsafe void Free() { delete p_; }
};
template <class B>
class Wrap : public B {
 public:
  int Read() const { return *this->p_; }
};
int main() {
  Wrap<Base> w;
  w.Reset();
  return w.Read();
}
