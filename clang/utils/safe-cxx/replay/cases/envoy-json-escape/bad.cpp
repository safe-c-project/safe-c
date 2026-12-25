// project: Envoy
// ref: https://github.com/envoyproxy/envoy/security/advisories/GHSA-56cj-wgg3-x943
// cause: CVE-2026-26309: the escaper writes one element past the presized result when the last character is a control character
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

std::vector<char> escape(std::string_view input) {
  std::size_t extra = 0;
  for (char c : input)
    if (static_cast<unsigned char>(c) < 0x20) extra += 5;
  std::vector<char> result(input.size() + extra, '\\');
  std::size_t position = 0;
  for (char c : input) {
    if (static_cast<unsigned char>(c) >= 0x20) {
      result[position] = c;
      ++position;
      continue;
    }
    std::string code("u00");
    code.push_back(static_cast<char>('0' + c / 16));
    code.push_back(static_cast<char>(c % 16 < 10 ? '0' + c % 16 : 'a' + c % 16 - 10));
    for (std::size_t i = 0; i < code.size(); ++i) result[position + 1 + i] = code[i];
    position += 6;
    result[position] = '\\';
  }
  return result;
}

int main() {
  std::vector<char> out = escape("invalid header key\x01");
  std::printf("%zu\n", out.size());
}
