// expect: a temporary of a class that holds a borrow
#include <memory>
#include <string>
#include <string_view>
int main() {
  std::shared_ptr<const void> p;
  {
    std::string s(40, 'x');
    p = std::make_shared<const std::string_view>(s);
  }
  return (*std::static_pointer_cast<const std::string_view>(p))[30];
}
