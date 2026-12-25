// project: OpenCC
// ref: https://github.com/BYVoid/OpenCC/pull/309
// fix: CVE-2018-16982: check the offset against the size of the file
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

struct BinaryDictFile {
  std::vector<char> key_buffer;
  std::vector<std::size_t> key_offsets;
};

std::string read_key(const BinaryDictFile &file, std::size_t offset) {
  std::string key;
  while (file.key_buffer[offset] != '\0') key.push_back(file.key_buffer[offset++]);
  return key;
}

std::vector<std::string> load_dictionary(const BinaryDictFile &file) {
  std::vector<std::string> keys;
  for (std::size_t offset : file.key_offsets) {
    if (offset >= file.key_buffer.size()) throw std::runtime_error("Invalid OpenCC binary dictionary (keyOffset)");
    keys.push_back(read_key(file, offset));
  }
  return keys;
}

int main() {
  BinaryDictFile file;
  for (char c : std::string("one two")) file.key_buffer.push_back(c == ' ' ? '\0' : c);
  file.key_buffer.push_back('\0');
  file.key_offsets = std::vector<std::size_t>{0, 4, 90};
  try {
    std::printf("%zu\n", load_dictionary(file).size());
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
