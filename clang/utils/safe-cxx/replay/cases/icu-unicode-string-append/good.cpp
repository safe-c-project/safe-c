// project: ICU
// ref: https://github.com/unicode-org/icu/pull/971
// fix: CVE-2020-10531: detect the overflow and set the string to bogus
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

// The original length is 32 bits and needs gigabytes of text to wrap; 16 bits here keep the case small.
using Length = std::uint16_t;

class UnicodeString {
public:
  void append(const std::u16string &text) {
    const Length old_length = length;
    const Length added = static_cast<Length>(text.size());
    if (added > std::numeric_limits<Length>::max() - old_length) {
      bogus = true;
      return;
    }
    const Length new_length = static_cast<Length>(old_length + added);
    if (new_length > array.size()) array.resize(new_length);
    for (Length i = 0; i < added; i++) array[std::size_t{old_length} + i] = text[i];
    length = new_length;
  }
  bool is_bogus() const { return bogus; }

private:
  std::vector<char16_t> array = std::vector<char16_t>(27);
  Length length = 0;
  bool bogus = false;
};

int main() {
  UnicodeString s;
  s.append(std::u16string(40000, u'a'));
  s.append(std::u16string(40000, u'b'));
  std::printf("%d\n", s.is_bogus());
}
