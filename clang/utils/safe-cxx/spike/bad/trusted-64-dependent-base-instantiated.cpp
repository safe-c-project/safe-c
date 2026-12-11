// expect: a base of an __unsafe class that is not __unsafe
// A dependent base of an __unsafe class template is checked when the
// template is instantiated.
#include <optional>
#include <string_view>
template <class B> class __unsafe Wrap : public B {};
int main() {
  Wrap<std::optional<std::string_view>> w;
  return w.has_value();
}
