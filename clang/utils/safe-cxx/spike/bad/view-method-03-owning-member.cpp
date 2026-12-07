// expect: a field of class type in a view class
#include <string>
#include <string_view>
class [[gsl::Pointer]] Named {
  std::string_view src_;
  std::string name_ = "name";
public:
  explicit Named(std::string_view s) : src_(s) {}
  std::string_view name() const { return name_; }
};
int main() {
  std::string s = "ab";
  std::string_view n = Named(s).name();
  return (int)n.size();
}
