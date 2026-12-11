// An iterator-like __unsafe class over a std::string: raw pointers inside,
// only the members that touch them are __unsafe.
#include <string>
#include <string_view>

class __unsafe CharCursor {
 public:
  explicit CharCursor(const std::string& s) { Init(s); }
  bool Valid() const { return Remaining() > 0; }
  char Get() const { return Peek(); }
  void Next() { Advance(); }
  int Count() const { return count_; }

 private:
  __unsafe void Init(const std::string& s) {
    p_ = s.data();
    end_ = s.data() + s.size();
  }
  __unsafe long Remaining() const { return end_ - p_; }
  __unsafe char Peek() const { return *p_; }
  __unsafe void Advance() {
    ++p_;
    ++count_;
  }
  const char* p_ = nullptr;
  const char* end_ = nullptr;
  int count_ = 0;
};

int main() {
  std::string s = "hello";
  int sum = 0;
  CharCursor c(s);
  for (; c.Valid(); c.Next())
    sum += c.Get();
  CharCursor d = c;
  return (sum + d.Count()) % 7;
}
