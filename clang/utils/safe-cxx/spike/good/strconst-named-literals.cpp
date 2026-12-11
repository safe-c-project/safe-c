// A constexpr pointer to a literal, or char array copied from one, with static
// storage is a string literal by another name.
#include <string>
#include <string_view>
constexpr const char* const kMsg = "bad file";
constexpr char kArr[] = "bad arr";
struct E { static constexpr const char* const kS = "static member"; };
std::string f() { return kMsg; }
std::string g() { return kArr; }
std::string h() { return E::kS; }
std::string_view sv() { return kMsg; }
std::string_view sva() {
  static constexpr char local[] = "static local";
  return local;
}
int main() { return f().size() + g().size() + h().size() + sv().size() + sva().size() == 0; }
