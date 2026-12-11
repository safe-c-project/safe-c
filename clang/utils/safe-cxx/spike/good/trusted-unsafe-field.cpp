// An __unsafe field (a buffer left uninitialized for speed) used only by
// __unsafe members; checked members use the ordinary fields.
#include <cstring>
#include <string>

class __unsafe Key {
 public:
  __unsafe explicit Key(const std::string& s) {
    n_ = s.size() < sizeof(space_) ? s.size() : sizeof(space_);
    std::memcpy(space_, s.data(), n_);
  }
  __unsafe char First() const { return n_ ? space_[0] : 0; }
  bool Empty() const { return n_ == 0; }

 private:
  __unsafe char space_[32];
  unsigned long n_ = 0;
};
int main() {
  std::string s = "abc";
  Key k(s);
  return k.Empty() || k.First() != 'a';
}
