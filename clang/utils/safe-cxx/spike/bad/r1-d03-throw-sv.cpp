// expect: throwing a reference, pointer, view or iterator
#include <string>
#include <string_view>
int main() {
  try {
    std::string s(100, 'a');
    throw std::string_view(s);
  } catch (std::string_view sv) {
    return sv[5];
  }
}
