// expect: an __unsafe class with a raw pointer field and its own destructor that does not declare its move constructor, move assignment
// A checked class may not derive from an __unsafe class: it would reach the
// base's raw fields.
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
class Derived : public Base {
 public:
  int Read() const { return *p_; }
};
int main() {
  Derived d;
  d.Reset();
  return d.Read();
}
