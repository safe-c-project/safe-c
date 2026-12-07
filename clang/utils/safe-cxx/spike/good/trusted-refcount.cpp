// A refcounted handle: the count and the shared block are raw.
#include <string>

class __unsafe Handle {
 public:
  explicit Handle(std::string v) { Make(std::move(v)); }
  Handle(const Handle& o) { Share(o); }
  Handle& operator=(const Handle&) = delete;
  Handle(Handle&&) = delete;
  Handle& operator=(Handle&&) = delete;
  ~Handle() { Release(); }
  const std::string& Value() const { return Get(); }
  int Refs() const { return Count(); }

 private:
  struct Block {
    std::string value;
    int refs = 1;
  };
  __unsafe void Make(std::string v) { b_ = new Block{std::move(v)}; }
  __unsafe void Share(const Handle& o) {
    b_ = o.b_;
    ++b_->refs;
  }
  __unsafe void Release() {
    if (--b_->refs == 0)
      delete b_;
  }
  __unsafe const std::string& Get() const { return b_->value; }
  __unsafe int Count() const { return b_->refs; }
  Block* b_ = nullptr;
};

int main() {
  Handle a(std::string("value"));
  int r = 0;
  {
    Handle b = a;
    r = b.Refs();
  }
  return a.Value() == "value" && r == 2 && a.Refs() == 1 ? 0 : 1;
}
