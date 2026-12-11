// A static pointer that is itself const and initialized from a string literal
// is the literal by another name, with or without constexpr.
#include <stdexcept>
#include <string>
#include <string_view>
namespace ErrorMsg {
const char* const YAML_DIRECTIVE_ARGS = "YAML directives must have exactly one argument";
const char* const END_OF_MAP = "end of map not found";
}
struct S {
  inline static const char* const kS = "static member";
};
std::string f() { return ErrorMsg::YAML_DIRECTIVE_ARGS; }
std::string g() { return std::string(ErrorMsg::END_OF_MAP) + ": key"; }
std::string h() { return S::kS; }
std::string_view sv() {
  static const char* const kLocal = "static local";
  return kLocal;
}
void thr() { throw std::runtime_error(ErrorMsg::END_OF_MAP); }
int main() { return f().size() + g().size() + h().size() + sv().size() == 0; }
