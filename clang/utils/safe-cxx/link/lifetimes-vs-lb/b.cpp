#include <string_view>
std::string_view pick(std::string_view a,
                      std::string_view b [[clang::lifetimebound]]) {
  return b;
}
