// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/f1cd34e63c2a0d9702be3d41462db7bfd0ae7da3
// cause: CVE-2019-11925: the length left for the second string adds one where it must subtract one
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

std::size_t bounded_length(const std::vector<char> &buffer, std::size_t at, std::size_t limit) {
  std::size_t n = 0;
  while (n < limit && buffer[at + n] != '\0') n++;
  return n;
}

struct ImageInfo {
  std::string company;
  std::string info;
};

ImageInfo process_app12(const std::vector<char> &buffer) {
  ImageInfo image;
  const std::size_t length = buffer.size();
  if (length <= 2) return image;
  const std::size_t l1 = bounded_length(buffer, 2, length - 2);
  for (std::size_t i = 0; i < l1; i++) image.company.push_back(buffer[2 + i]);
  if (length > 2 + l1 + 1) {
    const std::size_t l2 = bounded_length(buffer, 2 + l1 + 1, length - 2 - l1 + 1);
    for (std::size_t i = 0; i < l2; i++) image.info.push_back(buffer[2 + l1 + 1 + i]);
  }
  return image;
}

int main() {
  std::vector<char> section(48, 'x');
  section[0] = 0;
  section[1] = 48;
  section[8] = '\0';
  ImageInfo image = process_app12(section);
  std::printf("%zu %zu\n", image.company.size(), image.info.size());
}
