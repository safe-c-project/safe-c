// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/08193b7f0cd3910256e00d599f0f3eb2519c44ca
// cause: CVE-2020-1921: the terminator is stored at the length of the input salt, which can be longer than the buffer
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>

constexpr std::size_t kMaxSalt = 60;

std::string pad_salt(const std::string &salt) {
  std::array<char, kMaxSalt + 1> padded = {};
  padded[0] = '$';
  for (std::size_t i = 1; i < kMaxSalt; i++) padded[i] = '$';
  const std::size_t copied = std::min(kMaxSalt, salt.size());
  for (std::size_t i = 0; i < copied; i++) padded[i] = salt[i];
  padded[salt.size()] = '\0';
  std::string result;
  for (char c : padded) {
    if (c == '\0') break;
    result.push_back(c);
  }
  return result;
}

int main() {
  std::printf("%zu\n", pad_salt(std::string("$2y$07$usesomesillystringforsalt")).size());
  std::string crafted = std::string("$2d$20$");
  crafted += std::string(64, 'B');
  std::printf("%zu\n", pad_salt(crafted).size());
}
