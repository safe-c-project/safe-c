// A builder that owns a raw buffer; checked members use the std::string field.
#include <cstring>
#include <memory>
#include <string>

class __unsafe [[gsl::Owner]] Builder {
public:
  Builder() { Alloc(16); }
  Builder(const Builder&) = delete;
  Builder& operator=(const Builder&) = delete;
  Builder(Builder&&) = delete;
  Builder& operator=(Builder&&) = delete;
  ~Builder() { Free(); }
  void Add(char c) {
    if (Size() == Cap())
      Grow();
    Put(c);
    name_ += c;
  }
  std::string Finish() const { return Copy() + "/" + name_; }

 private:
  __unsafe void Alloc(size_t n) {
    buf_ = new char[n];
    cap_ = n;
  }
  __unsafe void Free() { delete[] buf_; }
  __unsafe size_t Size() const { return len_; }
  __unsafe size_t Cap() const { return cap_; }
  __unsafe void Grow() {
    char* b = new char[cap_ * 2];
    std::memcpy(b, buf_, len_);
    delete[] buf_;
    buf_ = b;
    cap_ *= 2;
  }
  __unsafe void Put(char c) { buf_[len_++] = c; }
  __unsafe std::string Copy() const { return std::string(buf_, len_); }
  char* buf_ = nullptr;
  size_t cap_ = 0;
  size_t len_ = 0;
  std::string name_;
};

int main() {
  auto b = std::make_unique<Builder>();
  for (int i = 0; i < 40; i++)
    b->Add('a' + i % 26);
  Builder local;
  local.Add('x');
  return b->Finish().size() == 81 && local.Finish() == "x/x" ? 0 : 1;
}
