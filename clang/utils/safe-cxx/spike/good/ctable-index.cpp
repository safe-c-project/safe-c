// A const table of numbers with static storage, read by an index: a constant
// index is checked at compile time, a run-time one traps when out of range.
#include <string>
static constexpr char hexDigits[] = "0123456789abcdef";
constexpr char kEnc[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
struct T { static constexpr int kPow[] = {1, 10, 100, 1000}; };
static const unsigned char kRev[4] = {3, 2, 1, 0};
std::string hex(unsigned v) {
  std::string s;
  for (int i = 0; i < 8; ++i)
    s += hexDigits[(v >> (28 - 4 * i)) & 0xf];
  return s;
}
std::string b64(unsigned v) {
  std::string s;
  s += kEnc[v & 63];
  s += kEnc[0];
  return s;
}
int pow10(unsigned i) { return T::kPow[i]; }
int rev(int i) {
  static constexpr unsigned char kLocal[] = {9, 8, 7};
  return kRev[i] + kLocal[i % 3] + 2[hexDigits];
}
int main() { return (hex(255) + b64(7)).size() + pow10(2) + rev(1) == 0; }
