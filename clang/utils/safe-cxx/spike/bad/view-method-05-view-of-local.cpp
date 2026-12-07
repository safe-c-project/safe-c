// expect: stack memory associated with local variable 'u' is returned
#include <string>
#include <string_view>
class [[gsl::Pointer]] Token {
  std::string_view text_;
public:
  explicit Token(std::string_view t) : text_(t) {}
  std::string_view upper() const {
    std::string u(text_);
    for (char &c : u)
      c = (char)(c & ~0x20);
    return u;
  }
};
int main() {
  std::string s = "ab";
  return (int)Token(s).upper().size();
}
