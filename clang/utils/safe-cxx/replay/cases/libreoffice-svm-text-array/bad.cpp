// project: LibreOffice
// ref: https://github.com/LibreOffice/core/commit/28e61b634353110445e334ccaa415d7fb6629d62
// cause: CVE-2017-7856: the last advance width of a two character text is stored at index length - 3
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// The old format stores one width less than the text has characters.
std::vector<std::int32_t> read_widths(const std::string &text, const std::vector<std::int32_t> &stored) {
  const std::size_t length = text.size();
  std::vector<std::int32_t> file = stored;
  file.resize(length);
  std::vector<std::int32_t> widths(length);
  for (std::size_t i = 0; i + 1 < length; i++) widths[i] = file[i];
  if (length > 1)
    widths[length - 3] = widths[length - 2] + file[length - 1] - file[length - 2];
  else if (length == 1)
    widths[0] = file[0];
  return widths;
}

int main() {
  std::vector<std::int32_t> stored = {10, 22, 31, 40};
  std::printf("%zu\n", read_widths(std::string("abcde"), stored).size());
  stored.resize(2);
  std::vector<std::int32_t> widths = read_widths(std::string("ab"), stored);
  long total = 0;
  for (std::int32_t w : widths) total += w;
  std::printf("%ld\n", total);
}
