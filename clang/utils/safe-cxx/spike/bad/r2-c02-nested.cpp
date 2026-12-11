// expect: storing a reference, pointer, view or iterator in an exception
#include <exception>
#include <string>
#include <string_view>
int main() {
  std::exception_ptr e;
  {
    std::string s(40, 'x');
    try {
      std::throw_with_nested(std::string_view(s));
    } catch (...) {
      e = std::current_exception();
    }
  }
  try {
    std::rethrow_exception(e);
  } catch (std::string_view sv) {
    return sv[30];
  }
  return 0;
}
