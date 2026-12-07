// expect: a variable whose type holds a borrow inside a class
// A heap-held view outlives the array it views.
#include <memory>
#include <string_view>
int main() {
  std::unique_ptr<std::string_view> p;
  {
    const char buf[] = "hello";
    p = std::make_unique<std::string_view>(buf);
  }
  return (*p)[0];
}
