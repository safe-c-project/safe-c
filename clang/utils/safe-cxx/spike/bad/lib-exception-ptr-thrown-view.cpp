// expect: throwing a reference, pointer, view or iterator
// A view thrown, kept in a std::exception_ptr past its string, and rethrown.
#include <exception>
#include <string>
#include <string_view>
int main() {
  std::exception_ptr e;
  {
    std::string s(40, 0x78);
    try {
      throw std::string_view(s);
    } catch (...) {
      e = std::current_exception();
    }
  }
  try {
    std::rethrow_exception(e);
  } catch (const std::string_view &sv) {
    return sv[30];
  }
  return 0;
}
