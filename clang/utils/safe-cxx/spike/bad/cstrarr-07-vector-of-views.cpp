// expect: local variable 'buf' does not live long enough
// A container of views outlives the array it views.
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string_view> v;
  {
    const char buf[] = "hello";
    v.push_back(std::string_view(buf));
  }
  return v[0][0];
}
